// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaPlayerElement/MediaSource.h"
#include "WinUI.types.g.h"
#include "WinUI.enumTypes.g.h"
#include "Metadata.h"
#include "runtime/Microsoft.UI.Xaml.Media/PathGeometry/PathMarkup.h"
#include <roapi.h>
#include <winrt/Microsoft.UI.Composition.SystemBackdrops.h>
#include <sstream>

namespace mux::runtime::markup
{
    using namespace winrt;
    Object from_literal(std::wstring_view type, hstring const& text)
    {
        if (type == L"Microsoft.UI.Xaml.Media.Geometry" || type == L"Microsoft.UI.Xaml.Media.PathGeometry")
            return geometry::parse_path(text);
        if (type == L"Microsoft.UI.Xaml.Media.PathFigureCollection") return geometry::parse_figures(text);
        if (type == L"Microsoft.UI.Xaml.Media.PointCollection") return geometry::parse_points(text);
        if (type == L"Microsoft.UI.Xaml.Media.DoubleCollection") return geometry::parse_doubles(text);
        using Uri = winrt::Windows::Foundation::Uri;
        if (type == L"Windows.Media.Playback.IMediaPlaybackSource") return media::playback_source(text);
        if (type == L"Windows.Foundation.Uri") return Uri(text);
        if (type == L"Microsoft.UI.Xaml.Media.ImageSource" || type == L"Microsoft.UI.Xaml.Media.Imaging.BitmapImage")
            return xaml::Media::Imaging::BitmapImage(Uri(L"ms-appx:///", text));
        return nullptr;
    }

    using Member = xaml::Markup::IXamlMember;
    using Name = std::wstring_view;
    using Activate = Object (*)();
    using Append = bool (*)(Object const&, Object const&);

    struct ClassInfo
    {
        Name name, parent, content, item;
        bool dictionary;
        Activate activate;
        Append add;
    };

    struct MemberInfo
    {
        Name owner, name, type;
        Property const* dp;
        Object (*get)(Object const&);
        void (*set)(Object const&, Object const&);
    };

    struct EnumValue
    {
        Name type, name;
        uint32_t value;
        Object (*box)(uint32_t);
    };

    struct PlatformEnum
    {
        Name type;
        bool flags;
        Object (*box)(uint32_t);
    };

    template<class T> static Object box_enum(uint32_t value)
    {
        return box(static_cast<T>(value));
    }

    static std::optional<uint32_t> enum_number(hstring const& text)
    {
        std::wistringstream input{ std::wstring(text) };
        input.imbue(std::locale::classic());
        int64_t value{};
        if (!(input >> value) || value < INT32_MIN || value > UINT32_MAX) return {};
        input >> std::ws;
        if (!input.eof()) return {};
        return static_cast<uint32_t>(value);
    }

    template<class T> constexpr Activate constructor()
    {
        if constexpr (std::is_default_constructible_v<T> && std::is_base_of_v<Object, T>)
            return []() -> Object { return T{}; };
        return nullptr;
    }

    template<class T> bool append(Object const& collection, Object const& item)
    {
        auto list = collection.try_as<T>();
        if (!list) return false;
        using Value = decltype(list.GetAt(0));
        list.Append(read<Value>(item));
        return true;
    }

#include "WinUI.metadata.g.inl"

    struct ReferenceType
    {
        Name name;
        Name parent{};
        bool primitive{};
        bool activatable{};
    };

#include "ControlsReferences.inl"

    static ReferenceType const* find_controls_reference(Name name)
    {
        auto entry = std::ranges::lower_bound(controlsReferences, name, {}, &ReferenceType::name);
        return entry != std::end(controlsReferences) && entry->name == name ? entry : nullptr;
    }

    static constexpr Name controlsTemplateMap = L"Windows.Foundation.Collections.IMap`2<String,Microsoft.UI.Xaml.DataTemplate>";

    // These names were accepted by the native XAML parser but are absent from the public WinMD.
    static constexpr EnumValue legacyConstants[]{
        { L"Microsoft.UI.Xaml.Media.Animation.ClockState", L"NotStarted", 3, &box_enum<xaml::Media::Animation::ClockState> },
        { L"Microsoft.UI.Xaml.Media.ElementCompositeMode", L"DestInvert", 3, &box_enum<xaml::Media::ElementCompositeMode> },
    };

    static Name trim_enum(Name text)
    {
        constexpr Name whitespace = L" \t\r\n";
        auto first = text.find_first_not_of(whitespace);
        return first == Name::npos ? Name{} : text.substr(first, text.find_last_not_of(whitespace) - first + 1);
    }

    static bool enum_equal(Name left, Name right)
    {
        return left.size() == right.size() &&
            CompareStringOrdinal(left.data(), int(left.size()), right.data(), int(right.size()), TRUE) == CSTR_EQUAL;
    }

    static Object platform_enum(Name type, hstring const& text)
    {
        auto platform = std::find_if(std::begin(platformEnums), std::end(platformEnums),
            [&](auto const& entry) { return entry.box && entry.type == type; });
        if (platform == std::end(platformEnums)) return nullptr;

        auto value = trim_enum(text);
        auto match = [&](Name token, std::optional<uint32_t> numeric = {}) -> uint32_t
        {
            constexpr Name operation = L"DataPackageOperation_";
            if (type == L"Windows.ApplicationModel.DataTransfer.DataPackageOperation" && token.starts_with(operation))
                token.remove_prefix(operation.size());
            if (type == L"Windows.UI.Text.FontStretch" && enum_equal(token, L"Medium")) token = L"Normal";
            for (auto const& entry : constants)
                if (entry.type == type && (platform->flags ? entry.name == token : enum_equal(entry.name, token) ||
                    (numeric && entry.value == *numeric))) return entry.value;
            throw hresult_invalid_argument(hstring(type));
        };
        if (!platform->flags) return platform->box(match(value, enum_number(text)));

        uint32_t bits{};
        while (!value.empty())
        {
            auto end = value.find_first_of(L", ");
            bits |= match(value.substr(0, end));
            if (end == Name::npos) break;
            value = trim_enum(value.substr(end));
            if (value.starts_with(L',')) value = trim_enum(value.substr(1));
        }
        return platform->box(bits);
    }

    // Only immutable metadata is process-wide. No apartment or projected
    // XAML object is retained by a type descriptor or a member descriptor.
    static ClassInfo const* find(Name name)
    {
        auto item = std::lower_bound(std::begin(classes), std::end(classes), name,
            [](ClassInfo const& info, Name key) { return info.name < key; });
        return item != std::end(classes) && item->name == name ? item : nullptr;
    }

    static auto const& member_index()
    {
        static const auto index = []
        {
            std::map<std::pair<Name, Name>, MemberInfo const*> result;
            for (auto const& member : members) result.emplace(std::pair{ member.owner, member.name }, &member);
            return result;
        }();
        return index;
    }

    void initialize() { (void)member_index(); }

    bool populate(Object const& collection, Object const& item)
    {
        for (auto const& info : classes)
            if (info.add && info.add(collection, item)) return true;
        return false;
    }

    static constexpr Name tabularReferenceTypes[]
    {
        L"Boolean",
        L"Double",
        L"Int32",
        L"Microsoft.UI.Xaml.Controls.ContentControl",
        L"Microsoft.UI.Xaml.Controls.Control",
        L"Microsoft.UI.Xaml.Controls.DataTemplateSelector",
        L"Microsoft.UI.Xaml.Controls.Orientation",
        L"Microsoft.UI.Xaml.Controls.Panel",
        L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase",
        L"Microsoft.UI.Xaml.Data.Binding",
        L"Microsoft.UI.Xaml.DataTemplate",
        L"Microsoft.UI.Xaml.DependencyObject",
        L"Microsoft.UI.Xaml.GridLength",
        L"Microsoft.UI.Xaml.Media.Brush",
        L"Microsoft.UI.Xaml.ResourceDictionary",
        L"Microsoft.UI.Xaml.Style",
        L"Microsoft.UI.Xaml.UIElement",
        L"Microsoft.UI.Xaml.Visibility",
        L"Object",
        L"String",
    };

    static constexpr Name tabularCompanionTypes[]
    {
        L"Microsoft.UI.Private.Controls.ResizeGripper",
        L"Microsoft.UI.Private.Controls.SortIndicator",
        L"Microsoft.UI.Private.Controls.SortIndicatorDirection",
        L"Microsoft.UI.Xaml.XamlTypeInfo.XamlControlsTabularXamlMetaDataProvider",
        L"Windows.Foundation.Collections.IVector`1<Microsoft.UI.Xaml.Controls.Tabular.TableViewColumn>",
    };

    static constexpr Name sortComparer = L"Microsoft.UI.Xaml.Controls.Tabular.ITableViewSortComparer";

    enum class TypeScope { Runtime, Controls, Tabular };

    static Type describe(Name name, TypeScope scope = TypeScope::Runtime);

    struct XamlMember : implements<XamlMember, Member>
    {
        explicit XamlMember(MemberInfo const& info, TypeScope scope) : info(info), scope(scope) {}
        bool IsAttachable() { return info.dp && info.dp->attached; }
        bool IsDependencyProperty() { return info.dp != nullptr; }
        bool IsReadOnly()
        {
            // The original provider exposed these dependency properties with
            // setters. The dependency object still validates the actual write.
            if (scope == TypeScope::Tabular && ((info.owner == L"Microsoft.UI.Xaml.Controls.Tabular.TableView" && info.name == L"Columns") ||
                (info.owner == L"Microsoft.UI.Xaml.Controls.Tabular.TableViewColumn" && info.name == L"ActualWidth")))
                return false;
            return info.dp ? !info.dp->writable : !info.set;
        }
        hstring Name() { return hstring(info.name); }
        markup::Type TargetType() { return describe(info.owner, scope); }
        markup::Type Type() { return describe(info.type, scope); }
        Object GetValue(Object const& instance)
        {
            if (!instance) throw hresult_invalid_argument();
            if (info.dp) return instance.as<xaml::DependencyObject>().GetValue(property(*info.dp));
            return info.get(instance);
        }
        void SetValue(Object const& instance, Object const& value)
        {
            if (!instance) throw hresult_invalid_argument();
            if (IsReadOnly()) throw hresult_illegal_method_call();
            if (info.dp)
            {
                auto target = instance.as<xaml::DependencyObject>();
                auto id = property(*info.dp);
                target.SetValue(id, converted_value(info.dp->xbfProperty, value, target.ReadLocalValue(id)));
            }
            else info.set(instance, value);
        }
        MemberInfo const& info;
        TypeScope scope;
    };

    template<class T> static Object number(hstring const& text)
    {
        std::wistringstream input{ std::wstring(text) };
        input.imbue(std::locale::classic());
        T result{};
        if (!(input >> result)) throw hresult_invalid_argument();
        input >> std::ws;
        if (!input.eof()) throw hresult_invalid_argument();
        return box_value(result);
    }

    struct XamlType : implements<XamlType, Type>
    {
        explicit XamlType(Name value, TypeScope scope)
            : name(value), scope(scope), tabular(scope == TypeScope::Tabular),
              tabularReference(tabular && std::ranges::binary_search(tabularReferenceTypes, name)),
              info(tabularReference ? nullptr : find(name)),
              controlsReference(!info && scope == TypeScope::Controls ? find_controls_reference(name) : nullptr) {}
        hstring FullName() { return hstring(name); }
        TypeName UnderlyingType()
        {
            using Kind = winrt::Windows::UI::Xaml::Interop::TypeKind;
            bool primitive = controlsReference ? controlsReference->primitive :
                tabularReference || (name.find(L'.') == Name::npos && !(tabular && name == L"ValueType"));
            return { FullName(), primitive ? Kind::Primitive : Kind::Metadata };
        }
        Type BaseType()
        {
            if (tabular && name == L"ValueType") return describe(L"Object", scope);
            if (controlsReference) return describe(controlsReference->parent, scope);
            return info ? describe(info->parent, scope) : nullptr;
        }
        bool IsConstructible() { return info ? info->activate != nullptr : controlsReference && controlsReference->activatable; }
        bool IsArray() { return name.ends_with(L"[]"); }
        bool IsCollection() { return info && info->add; }
        bool IsDictionary()
        {
            if (controlsReference && name == controlsTemplateMap) return true;
            if (tabular && name == L"Microsoft.UI.Xaml.Controls.Tabular.TabularControlsResources") return false;
            for (auto current = info; current; current = find(current->parent))
                if (current->dictionary) return true;
            return false;
        }
        bool IsMarkupExtension()
        {
            for (auto current = info; current; current = find(current->parent))
                if (current->name == L"Microsoft.UI.Xaml.Markup.MarkupExtension") return true;
            return false;
        }
        bool IsBindable() { return info != nullptr; }
        Type ItemType() { return controlsReference ? nullptr : IsDictionary() ? describe(L"Object", scope) : info ? describe(info->item, scope) : nullptr; }
        Type KeyType() { return !controlsReference && IsDictionary() ? describe(L"Object", scope) : nullptr; }
        Type BoxedType()
        {
            constexpr Name prefix = L"Windows.Foundation.IReference`1<";
            if (!name.starts_with(prefix) || !name.ends_with(L">")) return nullptr;
            return describe(name.substr(prefix.size(), name.size() - prefix.size() - 1), scope);
        }

        Member GetMember(hstring const& member)
        {
            auto const& index = member_index();
            for (auto current = info; current; current = find(current->parent))
            {
                auto it = index.find({ current->name, member });
                if (it != index.end()) return make<XamlMember>(*it->second, scope);
                if (tabular && std::ranges::binary_search(tabularReferenceTypes, current->parent)) break;
            }
            return nullptr;
        }
        Member ContentProperty()
        {
            for (auto current = info; current; current = find(current->parent))
                if (!current->content.empty()) return GetMember(hstring(current->content));
            return nullptr;
        }
        Object ActivateInstance()
        {
            if (!IsConstructible()) throw hresult_illegal_method_call();
            if (info) return info->activate();
            auto classId = FullName();
            Object instance;
            check_hresult(RoActivateInstance(static_cast<HSTRING>(get_abi(classId)),
                reinterpret_cast<::IInspectable**>(put_abi(instance))));
            return instance;
        }
        Object CreateFromString(hstring const& text)
        {
            if (controlsReference)
            {
                bool isEnum = false;
                for (auto const& entry : controlsReferenceConstants)
                {
                    if (entry.type != name) continue;
                    if (entry.name == text) return entry.box(entry.value);
                    isEnum = true;
                }
                if (isEnum) throw hresult_invalid_argument(FullName());
                return nullptr;
            }
            if (name == L"String" || name == L"Object") return box_value(text);
            if (name == L"Boolean")
            {
                if (text == L"True" || text == L"true" || text == L"1") return box_value(true);
                if (text == L"False" || text == L"false" || text == L"0") return box_value(false);
            }
            if (name == L"Double") return number<double>(text);
            if (name == L"Single") return number<float>(text);
            if (name == L"Int32") return number<int32_t>(text);
            if (name == L"UInt32") return number<uint32_t>(text);
            if (name == L"Int64") return number<int64_t>(text);
            if (name == L"UInt64") return number<uint64_t>(text);
            if (auto literal = from_literal(name, text)) return literal;
            if (name == L"Microsoft.UI.Xaml.PropertyPath") return xaml::PropertyPath(text);
            if (auto boxed = BoxedType()) return boxed.CreateFromString(text);
            if (auto result = platform_enum(name, text)) return result;
            auto numeric = enum_number(text);
            for (auto const& entry : constants)
                if (entry.box && entry.type == name && (entry.name == text || (numeric && entry.value == *numeric)))
                    return entry.box(entry.value);
            for (auto const& entry : legacyConstants)
                if (entry.type == name && (entry.name == text || (numeric && entry.value == *numeric)))
                    return entry.box(entry.value);
            if (tabularReference || (tabular && (name == sortComparer || name == L"ValueType"))) return nullptr;
            throw hresult_invalid_argument(FullName());
        }
        void AddToVector(Object const& instance, Object const& value)
        {
            if (!IsCollection() || !info->add(instance, value)) throw hresult_invalid_argument();
        }
        void AddToMap(Object const& instance, Object const& key, Object const& value)
        {
            if (!IsDictionary() || !instance) throw hresult_invalid_argument();
            if (controlsReference && name == controlsTemplateMap)
            {
                instance.as<winrt::Windows::Foundation::Collections::IMap<hstring, xaml::DataTemplate>>()
                    .Insert(read<hstring>(key), read<xaml::DataTemplate>(value));
                return;
            }
            instance.as<winrt::Windows::Foundation::Collections::IMap<Object, Object>>().Insert(key, value);
        }
        void RunInitializer()
        {
            for (auto const& entry : members)
                if (entry.owner == name && entry.dp) property(*entry.dp);
        }
        Name name;
        TypeScope scope;
        bool tabular;
        bool tabularReference;
        ClassInfo const* info;
        ReferenceType const* controlsReference;
    };

    static Type describe(Name name, TypeScope scope)
    {
        if (name.empty()) return nullptr;
        return make<XamlType>(name, scope);
    }

    static Type resolve_known_type(Name name, TypeScope scope)
    {
        if (auto info = find(name)) return describe(info->name, scope);
        for (auto const& entry : constants)
            if (entry.box && entry.type == name) return describe(entry.type, scope);
        return nullptr;
    }

    Type resolve(Name name) { return resolve_known_type(name, TypeScope::Runtime); }

    Type resolve_provider_type(Name name, bool tabular)
    {
        constexpr Name tabularNamespace = L"Microsoft.UI.Xaml.Controls.Tabular.";
        if (!tabular)
        {
            if (name.starts_with(tabularNamespace)) return nullptr;
            if (auto type = resolve_known_type(name, TypeScope::Controls)) return type;
            if (auto entry = find_controls_reference(name)) return describe(entry->name, TypeScope::Controls);
            return nullptr;
        }

        // Use names backed by static storage because IXamlType may outlive
        // the hstring passed to GetXamlType.
        for (auto type : tabularReferenceTypes)
            if (type == name) return describe(type, TypeScope::Tabular);
        if (name == sortComparer) return describe(sortComparer, TypeScope::Tabular);
        if (name == L"ValueType") return describe(L"ValueType", TypeScope::Tabular);
        if (!name.starts_with(tabularNamespace) && !std::ranges::binary_search(tabularCompanionTypes, name))
            return nullptr;
        return resolve_known_type(name, TypeScope::Tabular);
    }
}
