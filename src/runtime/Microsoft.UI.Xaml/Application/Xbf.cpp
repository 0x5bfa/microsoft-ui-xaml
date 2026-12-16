// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "XamlEtw.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Storyboard/Storyboard.h"
#include "WinUI.enumTypes.g.h"
#include "runtime/Microsoft.UI.Xaml/DebugSettings/DebugSettings.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBase.h"
#include <winrt/Windows.Media.Playback.h>
#include "runtime/Microsoft.UI.Xaml.Controls/ControlTemplate/ControlTemplate.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsPanelTemplate/ItemsPanelTemplate.h"
#include "runtime/Microsoft.UI.Xaml/Application/Application.h"
#include "runtime/Microsoft.UI.Xaml.Data/Binding/Binding.h"
#include "runtime/Microsoft.UI.Xaml.Data/BindingExpressionBase/BindingExpressionBase.h"
#include "runtime/Microsoft.UI.Xaml.Resources/CustomXamlResourceLoader/CustomXamlResourceLoader.h"
#include "runtime/Microsoft.UI.Xaml/DataTemplate/DataTemplate.h"
#include "runtime/Microsoft.UI.Xaml.Markup/MarkupExtension/MarkupServices.h"
#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "runtime/Microsoft.UI.Xaml/ResourceDictionary/ResourceDictionary.h"
#include "runtime/Microsoft.UI.Xaml/Resources/ResourceStream.h"
#include "runtime/Microsoft.UI.Xaml/Setter/Setter.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml.Markup/XamlReader/Syntax.h"
#include "runtime/Microsoft.UI.Xaml.XamlTypeInfo/Metadata/Metadata.h"
#include "runtime/Microsoft.UI.Xaml.Documents/TextElement/TextElement.h"
#include "WinUI.projections.g.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>
#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>
#include <sstream>

namespace mux::runtime
{
    using namespace winrt;

    namespace symbols
    {
#include "WinUI.states.g.inl"
    }

    // XBF v2 uses byte-aligned little-endian records. Bound each table and
    // node stream independently, including unaligned UTF-16 and float values.
    struct Reader
    {
        std::span<uint8_t const> data;
        uint32_t streamIndex{};

        auto take(size_t n)
        {
            if (n > data.size()) throw hresult_invalid_argument();
            auto part = data.first(n);
            data = data.subspan(n);
            return part;
        }

        template<class T> T read()
        {
            T value;
            std::memcpy(&value, take(sizeof(T)).data(), sizeof(T));
            return value;
        }

        hstring text()
        {
            auto count = read<uint32_t>();
            auto bytes = take(size_t(count) * sizeof(wchar_t));
            std::wstring value(count, L'\0');
            std::memcpy(value.data(), bytes.data(), bytes.size());
            return hstring(value);
        }

        uint32_t number()
        {
            uint32_t value{};
            for (unsigned shift = 0; shift <= 28; shift += 7)
            {
                auto byte = read<uint8_t>();
                if (shift == 28 && (byte & 0xf0)) throw hresult_invalid_argument();
                value |= uint32_t(byte & 0x7f) << shift;
                if (!(byte & 0x80)) return value;
            }
            throw hresult_invalid_argument();
        }

        uint16_t stable()
        {
            auto id = read<uint16_t>();
            if (!(id & 0x8000)) throw hresult_not_implemented(L"XBF local type or member");
            return id & 0x7fff;
        }
    };

    template<class T> Object construct()
    {
        if constexpr (std::is_default_constructible_v<T>) return T{};
        throw hresult_not_implemented(L"XBF constructor");
    }

    template<class T> static Object scalar(Object const& value, Object const& previous = nullptr)
    {
        if constexpr (std::is_enum_v<T>)
        {
            if (auto text = value.try_as<hstring>())
                return markup::syntax::literal(markup::syntax::type_name(hstring(winrt::name_of<T>())), *text);
            return value;
        }
        if constexpr (std::is_same_v<T, xaml::Media::Brush>)
        {
            if (auto color = value.try_as<winrt::Windows::UI::Color>())
            {
                if (auto brush = previous.try_as<xaml::Media::SolidColorBrush>(); brush && brush.Color() == *color)
                    return brush;
                return xaml::Media::SolidColorBrush(*color);
            }
            return value;
        }
        if constexpr (std::is_base_of_v<Object, T> && !std::is_same_v<T, xaml::Media::Brush> &&
            !std::is_same_v<T, xaml::Media::FontFamily>)
        {
            if (auto text = value.try_as<hstring>())
                if (auto converted = markup::from_literal(winrt::name_of<T>(), *text)) return converted;
            if constexpr (std::is_same_v<T, xaml::Media::ImageSource> || std::is_same_v<T, xaml::Media::Imaging::BitmapImage>)
                if (auto uri = value.try_as<winrt::Windows::Foundation::Uri>()) return xaml::Media::Imaging::BitmapImage(uri);
            return value;
        }
        if constexpr (std::is_same_v<T, xaml::GridLength>)
        {
            if (auto pixels = value.try_as<double>())
            {
                if (!std::isfinite(*pixels) || *pixels < 0) throw hresult_invalid_argument();
                return box_value(T{ *pixels, xaml::GridUnitType::Pixel });
            }
        }
        if constexpr (std::is_same_v<T, winrt::Windows::UI::Text::FontWeight>)
        {
            if (auto text = value.try_as<winrt::Windows::Foundation::IReference<hstring>>())
            {
                constexpr std::pair<std::wstring_view, uint16_t> weights[]{
                    { L"Thin", 100 }, { L"ExtraLight", 200 }, { L"UltraLight", 200 }, { L"Light", 300 },
                    { L"SemiLight", 350 }, { L"Normal", 400 }, { L"Regular", 400 }, { L"Medium", 500 },
                    { L"SemiBold", 600 }, { L"DemiBold", 600 }, { L"Bold", 700 }, { L"ExtraBold", 800 },
                    { L"UltraBold", 800 }, { L"Black", 900 }, { L"Heavy", 900 },
                    { L"ExtraBlack", 950 }, { L"UltraBlack", 950 }
                };
                for (auto [name, weight] : weights)
                    if (text.Value() == name) return box_value(T{ weight });
                throw hresult_invalid_argument(L"Invalid font weight");
            }
            if (auto integer = value.try_as<winrt::Windows::Foundation::IReference<int32_t>>())
            {
                auto weight = integer.Value();
                if (weight < 0 || weight > UINT16_MAX) throw hresult_invalid_argument();
                return box_value(T{ uint16_t(weight) });
            }
        }
        if constexpr (std::is_same_v<T, xaml::Media::FontFamily>)
        {
            if (auto text = value.try_as<hstring>()) return xaml::Media::FontFamily(*text);
            return value;
        }
        if constexpr (std::is_same_v<T, winrt::Windows::Foundation::Point>)
        {
            if (auto text = value.try_as<winrt::Windows::Foundation::IReference<hstring>>())
            {
                std::wistringstream input{ std::wstring(text.Value()) };
                input.imbue(std::locale::classic());
                T point;
                wchar_t separator{};
                if (!(input >> point.X >> separator >> point.Y) || separator != L',' ||
                    !std::isfinite(point.X) || !std::isfinite(point.Y)) throw hresult_invalid_argument();
                input >> std::ws;
                if (!input.eof()) throw hresult_invalid_argument();
                return box_value(point);
            }
        }
        if constexpr (std::is_same_v<T, xaml::CornerRadius> || std::is_same_v<T, xaml::Thickness>)
        {
            if (value.try_as<winrt::Windows::Foundation::IReference<hstring>>())
            {
                std::wistringstream input{ std::wstring(unbox_value<hstring>(value)) };
                input.imbue(std::locale::classic());
                double parts[4]{};
                unsigned count{};
                for (;;)
                {
                    if (count == 4 || !(input >> parts[count]) || !std::isfinite(parts[count]))
                        throw hresult_invalid_argument();
                    ++count;
                    input >> std::ws;
                    if (input.eof()) break;
                    if (input.get() != L',') throw hresult_invalid_argument();
                }
                if (count == 1) return box_value(T{ parts[0], parts[0], parts[0], parts[0] });
                if constexpr (std::is_same_v<T, xaml::Thickness>)
                    if (count == 2) return box_value(T{ parts[0], parts[1], parts[0], parts[1] });
                if (count != 4) throw hresult_invalid_argument();
                return box_value(T{ parts[0], parts[1], parts[2], parts[3] });
            }
        }
        if constexpr (!std::is_base_of_v<Object, T>) return box_value(unbox_value<T>(value));
    }

    static Object convert(uint16_t type, Object const& value)
    {
        switch (type)
        {
#include "WinUI.scalars.g.inl"
        default: throw hresult_not_implemented(L"Unknown XBF scalar type " + to_hstring(type));
        }
    }

    static Object enum_value(uint16_t type, uint32_t value)
    {
        switch (type)
        {
#include "WinUI.enums.g.inl"
        default: throw hresult_not_implemented(L"Unknown XBF enum type");
        }
    }

    static Object activate(uint16_t type)
    {
        switch (type)
        {
#include "WinUI.xbf.g.inl"
        default: throw hresult_not_implemented(L"Unknown XBF type " + to_hstring(type));
        }
    }

    static Property const* stable_property(uint16_t id)
    {
        for (auto key : properties) if (id && key->xbfProperty == id) return key;
        return nullptr;
    }

    static Identifier member(uint16_t id)
    {
        if (auto key = stable_property(id)) return property(*key);
        throw hresult_not_implemented(L"Unknown XBF property " + to_hstring(id));
    }

    static Object get_member(Object const& owner, uint16_t id)
    {
        switch (id)
        {
#include "WinUI.collections.g.inl"
        case symbols::VisualStateManager_VisualStateGroups:
            return xaml::VisualStateManager::GetVisualStateGroups(owner.as<xaml::FrameworkElement>());
        default: return owner.as<xaml::DependencyObject>().GetValue(member(id));
        }
    }

    static hstring type_name(uint16_t type)
    {
        switch (type)
        {
        case symbols::Boolean: return L"Boolean";
        case symbols::Double: return L"Double";
        case symbols::Int32: return L"Int32";
        case symbols::String: return L"String";
        case symbols::Uri: return L"Windows.Foundation.Uri";
        case symbols::Color: return L"Windows.UI.Color";
        case symbols::Point: return L"Windows.Foundation.Point";
#include "WinUI.names.g.inl"
        default: throw hresult_not_implemented(L"Unknown XBF type name");
        }
    }

    static void set_type(Object const& owner, uint16_t id, hstring const& name)
    {
        TypeName value{ name, winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata };
        switch (id)
        {
#include "WinUI.typeSetters.g.inl"
        default: throw hresult_not_implemented(L"Unknown XBF type property");
        }
    }

    Object converted_value(uint16_t id, Object const& value, Object const& previous)
    {
        switch (id)
        {
#include "WinUI.conversions.g.inl"
        default: return value;
        }
    }

    static winrt::Windows::Foundation::TimeSpan time_span(Object const& value)
    {
        using Duration = winrt::Windows::Foundation::TimeSpan;
        if (auto typed = value.try_as<winrt::Windows::Foundation::IReference<Duration>>()) return typed.Value();
        std::wistringstream input{ std::wstring(unbox_value<hstring>(value)) };
        input.imbue(std::locale::classic());
        int hours{}, minutes{};
        double seconds{};
        wchar_t first{}, second{};
        if (!(input >> hours >> first >> minutes >> second >> seconds) || first != L':' || second != L':' ||
            hours < 0 || hours >= 256204778 || minutes < 0 || minutes >= 60 || !(seconds >= 0 && seconds < 60))
            throw hresult_invalid_argument();
        input >> std::ws;
        if (!input.eof()) throw hresult_invalid_argument();
        return std::chrono::hours(hours) + std::chrono::minutes(minutes) + Duration(std::llround(seconds * 10000000));
    }

    static xaml::PropertyPath property_path(Object const& value)
    {
        if (auto text = value.try_as<hstring>()) return xaml::PropertyPath(*text);
        return value.as<xaml::PropertyPath>();
    }

    static void set_member(Object const& owner, uint16_t id, Object const& value)
    {
        switch (id)
        {
#include "WinUI.objectSetters.g.inl"
        default:
            if (id == xaml::implementation::FrameworkElement::StyleDescriptor.xbfProperty)
                get_self<xaml::implementation::FrameworkElement>(owner.as<xaml::FrameworkElement>())->set_parsed_style(value);
            else owner.as<xaml::DependencyObject>().SetValue(member(id), converted_value(id, value));
        }
    }

    struct Xbf : std::enable_shared_from_this<Xbf>
    {
        using Control = xaml::Controls::Control;
        using Dictionary = xaml::ResourceDictionary;
        using Element = xaml::FrameworkElement;
        using Resources = std::vector<weak_ref<Dictionary>>;

        winrt::Windows::Foundation::Uri baseUri{ nullptr };
        hstring resourceBase;
        std::vector<hstring> strings;
        std::vector<std::vector<uint8_t>> programs;

        struct LocalMember { uint32_t owner; hstring name; };
        using Provider = xaml::Markup::IXamlMetadataProvider;
        std::vector<hstring> types;
        std::vector<hstring> uris;
        std::vector<LocalMember> members;
        weak_ref<Provider> provider;
        using Connector = xaml::Markup::IComponentConnector;
        weak_ref<Connector> eventRoot;

        static weak_ref<Connector> weak_connector(Connector const& connector)
        {
            if (connector.try_as<::IWeakReferenceSource>()) return make_weak(connector);
            return {};
        }

        static Connector binding_connector(Connector const& root, Connector const& outer, int32_t id, Object const& target)
        {
            if (outer)
                if (auto connector = outer.GetBindingConnector(id, target)) return connector;
            if (root) return root.GetBindingConnector(id, target);
            return nullptr;
        }

        template<class T> static T const& at(std::vector<T> const& values, uint32_t index)
        {
            if (index >= values.size()) throw hresult_invalid_argument();
            return values[index];
        }

        void read_metadata(Reader meta, uint32_t minor, std::span<uint8_t const> data)
        {
            // Six file-relative tables: strings, assemblies, CLR namespaces, types,
            // properties and XML namespaces. The header offsets exclude the file prefix.
            uint64_t offsets[7]{};
            for (size_t i = 0; i < 6; ++i) offsets[i] = meta.read<uint64_t>();
            offsets[6] = data.size();
            if (offsets[0] < 56 || !std::is_sorted(std::begin(offsets), std::end(offsets)))
                throw hresult_invalid_argument();
            auto table = [&](size_t i) -> Reader
            {
                return { data.subspan(size_t(offsets[i]), size_t(offsets[i + 1] - offsets[i])) };
            };
            auto text = table(0);
            for (auto count = text.read<uint32_t>(); count; --count)
            {
                strings.push_back(text.text());
                if (minor >= 1 && text.read<uint16_t>()) throw hresult_invalid_argument();
            }
            auto namespaces = table(2);
            std::vector<hstring> clr;
            for (auto count = namespaces.read<uint32_t>(); count; --count)
            {
                namespaces.read<uint32_t>(); // WinRT names already include the CLR namespace.
                clr.push_back(at(strings, namespaces.read<uint32_t>()));
            }
            auto xml = table(5);
            for (auto count = xml.read<uint32_t>(); count; --count)
                uris.push_back(at(strings, xml.read<uint32_t>()));
            auto typeTable = table(3);
            for (auto count = typeTable.read<uint32_t>(); count; --count)
            {
                auto flags = typeTable.read<uint32_t>();
                auto ns = typeTable.read<uint32_t>();
                auto name = at(strings, typeTable.read<uint32_t>());
                auto prefix = (flags & 2) ? at(uris, ns) : at(clr, ns);
                if (std::wstring_view(prefix).starts_with(L"using:")) prefix = hstring(std::wstring_view(prefix).substr(6));
                if (prefix == L"http://schemas.microsoft.com/client/2007" ||
                    prefix == L"http://schemas.microsoft.com/winfx/2006/xaml/presentation")
                {
                    // The presentation namespace covers several WinRT namespaces.
                    // Resolve local owners such as attached-property providers by
                    // their registered type names before consulting app metadata.
                    static constexpr std::wstring_view names[]{
#include "WinUI.xamlNames.g.inl"
                    };
                    std::wstring_view owner;
                    for (auto type : names)
                    {
                        if (type.substr(type.rfind(L'.') + 1) != name) continue;
                        if (!owner.empty()) throw hresult_invalid_argument(L"Ambiguous XAML owner");
                        owner = type;
                    }
                    if (!owner.empty()) { types.emplace_back(owner); continue; }
                }
                types.push_back(prefix.empty() ? name : prefix + L"." + name);
            }
            auto propertyTable = table(4);
            for (auto count = propertyTable.read<uint32_t>(); count; --count)
            {
                propertyTable.read<uint32_t>(); // flags
                auto owner = propertyTable.read<uint32_t>();
                auto name = at(strings, propertyTable.read<uint32_t>());
                members.push_back({ owner, name });
            }
        }

        xaml::Markup::IXamlType local_type(uint32_t id)
        {
            auto const& name = at(types, id);
            if (auto type = markup::resolve(name)) return type;
            auto resolver = provider.get();
            if (!resolver) throw hresult_no_interface(L"XBF requires an application metadata provider");
            auto type = resolver.GetXamlType(name);
            if (!type) throw hresult_error(REGDB_E_CLASSNOTREG, name);
            return type;
        }

        Object construct_local(uint16_t id)
        {
            auto const& name = at(types, id);
#include "WinUI.local.g.inl"
            auto resolved = local_type(id);
            resolved.RunInitializer();
            return resolved.ActivateInstance();
        }

        xaml::Markup::IXamlMember local_member(uint16_t id)
        {
            auto const& property = at(members, id);
            auto value = local_type(property.owner).GetMember(property.name);
            if (!value) throw hresult_invalid_argument(L"Unknown XBF member");
            return value;
        }

        xaml::Markup::IXamlMember member_info(uint16_t id)
        {
            if (!(id & 0x8000)) return local_member(id);
            auto stable = uint16_t(id & 0x7fff);
            if (auto key = stable_property(stable)) return markup::target_member(property(*key));
            // Writer intrinsics also participate in markup extension target services.
            switch (stable)
            {
            case symbols::Binding_Source: return markup::resolve(name_of<xaml::Data::Binding>()).GetMember(L"Source");
            case symbols::Binding_Path: return markup::resolve(name_of<xaml::Data::Binding>()).GetMember(L"Path");
            case symbols::Style_TargetType: return markup::resolve(name_of<xaml::Style>()).GetMember(L"TargetType");
            case symbols::ControlTemplate_TargetType: return markup::resolve(name_of<xaml::Controls::ControlTemplate>()).GetMember(L"TargetType");
            }
            // Projected accessors without a DP have their own generated setters.
            return nullptr;
        }

        Object member_value(Object const& owner, xaml::Markup::IXamlMember const& field, Object const& value)
        {
            if (!field || !value) return value;
            auto type = field.Type();
            if (auto setter = owner.try_as<xaml::Setter>(); setter && setter.Property() && field.Name() == L"Value")
                type = markup::target_member(setter.Property()).Type();
            if (auto text = value.try_as<hstring>()) return markup::syntax::typed_literal(type, *text, baseUri);
            if (type && type.FullName() == name_of<xaml::Duration>())
                if (auto span = value.try_as<winrt::Windows::Foundation::TimeSpan>())
                    return box_value(xaml::Duration{ *span, xaml::DurationType::TimeSpan });
            if (type && type.FullName() == name_of<xaml::Media::Animation::KeyTime>())
            {
                using Duration = winrt::Windows::Foundation::TimeSpan;
                if (auto span = value.try_as<Duration>()) return box_value(xaml::Media::Animation::KeyTime{ *span });
                if (auto number = value.try_as<double>())
                {
                    auto ticks = std::chrono::duration<double, Duration::period>(std::chrono::duration<double>(*number)).count();
                    if (!(ticks >= 0 && ticks < double(std::numeric_limits<int64_t>::max())))
                        throw hresult_invalid_argument(L"Invalid XBF key time");
                    return box_value(xaml::Media::Animation::KeyTime{ Duration(static_cast<int64_t>(ticks)) });
                }
            }
            // XBF stores both Single and Double as a 32-bit float. The reader
            // normally boxes a Double, so restore Single for typed WinRT setters.
            if (type && (type.FullName() == L"Single" || type.FullName() == L"Windows.Foundation.IReference`1<Single>"))
                if (auto number = value.try_as<double>()) return box_value(static_cast<float>(*number));
            return value;
        }

        Object scalar_value(Reader& nodes)
        {
            auto token = nodes.read<uint16_t>();
            auto stable = uint16_t(token & 0x7fff);
            if ((token & 0x8000) && !nodes.data.empty() && nodes.data.front() == 11)
            {
                nodes.read<uint8_t>();
                if (nodes.read<uint16_t>() != stable) throw hresult_invalid_argument(L"Mismatched XBF enum type");
                return enum_value(stable, nodes.read<uint32_t>());
            }
            auto value = constant(nodes);
            if (auto text = value.try_as<hstring>())
            {
                auto name = token & 0x8000 ? type_name(stable) : at(types, token);
                if (name == L"Windows.Foundation.Uri" && baseUri)
                    return winrt::Windows::Foundation::Uri(baseUri.AbsoluteUri(), *text);
                if (!(token & 0x8000) && std::wstring_view(name).find(L'.') != std::wstring_view::npos &&
                    !std::wstring_view(name).starts_with(L"Windows."))
                    return markup::syntax::typed_literal(local_type(token), *text, baseUri);
                return markup::syntax::literal(markup::syntax::type_name(name), *text);
            }
            if (token & 0x8000) return convert(stable, value);
            auto const& name = at(types, token);
            if (name == L"Single") return box_value(static_cast<float>(unbox_value<double>(value)));
            throw hresult_invalid_argument(L"Invalid XBF scalar " + name);
        }

        hstring type_reference(Reader& nodes) const
        {
            auto type = nodes.read<uint16_t>();
            return type & 0x8000 ? type_name(type & 0x7fff) : at(types, type);
        }

        static Identifier named_property(hstring const& owner, hstring const& name)
        {
            for (auto dp : properties)
                if (dp->owner == owner && dp->name == name) return property(*dp);
            return nullptr;
        }

        Identifier property_reference(Reader& nodes) const
        {
            return property_reference(nodes.read<uint16_t>());
        }

        Identifier property_reference(uint16_t id, Object const& target = nullptr) const
        {
            if (id & 0x8000) return member(id & 0x7fff);
            auto const& local = at(members, id);
            auto const& owner = at(types, local.owner);
            if (auto dp = named_property(owner, local.name)) return dp;
            if (target)
                if (auto dp = find_property(target, local.name)) return dp;
            throw hresult_not_implemented(L"Unknown XBF property " + owner + L"." + local.name);
        }

        void template_binding(Control const& parent, Object const& target, uint16_t id, Identifier const& source)
        {
            using Template = xaml::Controls::implementation::ControlTemplate;
            auto stable = uint16_t(id & 0x7fff);
            auto field = id & 0x8000 ? nullptr : local_member(id);
            // Projected members like Border.Child have a setter but no template
            // value slot. Writer may refer to them through the local member table.
            if (field ? !field.IsDependencyProperty() : !stable_property(stable))
            {
                auto apply = [weak = make_weak(target.as<Element>()), stable, field](
                    xaml::DependencyObject const& owner, Identifier const& key)
                {
                    if (auto child = weak.get())
                    {
                        auto value = owner.GetValue(key);
                        if (field) field.SetValue(child, value);
                        else set_member(child, stable, value);
                    }
                };
                Template::bind(parent, source, apply);
                return;
            }
            Template::bind(parent, source, target.as<Element>(), property_reference(id, target));
        }

        Object get(Object const& owner, uint16_t id)
        {
            Object result{ nullptr };
            if (id & 0x8000) result = get_member(owner, id & 0x7fff);
            else
            {
                auto const& local = at(members, id);
                if (auto dp = named_property(at(types, local.owner), local.name))
                    result = owner.as<xaml::DependencyObject>().GetValue(dp);
                else result = local_member(id).GetValue(owner);
            }
            if (!result)
            {
                auto field = member_info(id);
                auto type = field ? field.Type() : nullptr;
                if (!type || field.IsReadOnly() || !type.IsConstructible() || (!type.IsCollection() && !type.IsDictionary()))
                    throw hresult_invalid_argument(L"Missing XBF collection");
                type.RunInitializer();
                result = type.ActivateInstance();
                if (!result) throw hresult_invalid_argument();
                field.SetValue(owner, result);
            }
            return result;
        }

        void set(Object const& owner, uint16_t id, Object const& value)
        {
            if (id & 0x8000) set_member(owner, id & 0x7fff, value);
            else
            {
                auto const& local = at(members, id);
                auto const& name = at(types, local.owner);
#include "WinUI.localSetters.g.inl"
                if (auto dp = named_property(name, local.name))
                {
                    auto& key = descriptor(dp);
                    auto typed = value;
                    if (key.validate == &validate_value<double> ||
                        key.validate == &validate_value<winrt::Windows::Foundation::IReference<double>>)
                    {
                        if (auto text = value.try_as<hstring>())
                        {
                            std::wistringstream input{ std::wstring(*text) };
                            input.imbue(std::locale::classic());
                            double number{};
                            if (!(input >> number) || !std::isfinite(number)) throw hresult_invalid_argument();
                            input >> std::ws;
                            if (!input.eof()) throw hresult_invalid_argument();
                            typed = box_value(number);
                        }
                    }
                    owner.as<xaml::DependencyObject>().SetValue(dp, typed);
                }
                else local_member(id).SetValue(owner, value);
            }
        }


        hstring string(Reader& input)
        {
            size_t index = input.read<uint16_t>() & 0x7fff;
            if (index >= strings.size()) throw hresult_invalid_argument();
            return strings[index];
        }

        Reader stream(uint32_t index, uint32_t offset = 0) const
        {
            if (index >= programs.size() || offset >= programs[index].size()) throw hresult_invalid_argument();
            return { std::span(programs[index]).subspan(offset), index };
        }

        uint32_t deferred_stream(Reader& nodes)
        {
            auto index = nodes.number();
            // The writer allocates a child stream after its parent. Reject back edges.
            if (index <= nodes.streamIndex || index >= programs.size()) throw hresult_invalid_argument();
            auto statics = nodes.number();
            auto themes = nodes.number();
            for (uint64_t count = uint64_t(statics) + themes; count; --count) string(nodes);
            return index;
        }

        static Resources dictionaries(std::vector<Object> const& stack, Resources const& outer)
        {
            auto result = outer;
            for (auto const& value : stack)
            {
                if (auto dictionary = value.try_as<Dictionary>())
                {
                    // A theme branch defers its static references in the containing
                    // dictionary's scope, including when queried by name directly.
                    if (get_self<xaml::implementation::ResourceDictionary>(dictionary)->themeMap) break;
                    result.emplace_back(dictionary);
                }
                else if (auto element = value.try_as<Element>()) result.emplace_back(element.Resources());
            }
            return result;
        }

        static Object lookup(Resources const& scope, Object const& key)
        {
            for (auto it = scope.rbegin(); it != scope.rend(); ++it)
                if (auto dict = it->get())
                    if (auto source = get_self<xaml::implementation::ResourceDictionary>(dict)->find(key))
                        return source.Lookup(key);
            if (auto app = xaml::implementation::Application::Current(); app && app.Resources().HasKey(key))
                return app.Resources().Lookup(key);
            if (auto system = xaml::implementation::Application::system_resources(); system && system.HasKey(key))
                return system.Lookup(key);
            auto message = L"Missing XBF resource " + unbox_value<hstring>(key);
            xaml::implementation::DebugSettings::resource_failed(message);
            throw hresult_out_of_bounds(message);
        }

        void dictionary(Reader& nodes, Dictionary const& value, Resources const& scope, markup::Namespaces const& namespaces)
        {
            auto index = deferred_stream(nodes);
            auto version = nodes.number();
            if (version != 12 && version != 10) throw hresult_not_implemented(L"XBF dictionary version");
            auto dict = get_self<xaml::implementation::ResourceDictionary>(value);
            auto entries = [&](bool implicit)
            {
                for (auto count = nodes.number(); count; --count)
                {
                    auto name = string(nodes);
                    // ResourceKeyStorage reserves bit zero for type keys.
                    bool type = version == 12 ? (nodes.read<uint64_t>() & 1) != 0 : implicit;
                    xaml::implementation::ResourceDictionary::Key key{ name, type };
                    auto offset = nodes.number();
                    stream(index, offset);
                    auto create = [self = shared_from_this(), scope, index, offset, namespaces](Dictionary const& owner)
                    {
                        auto resources = scope;
                        if (resources.empty() || !resources.back().get()) resources.emplace_back(owner);
                        return self->run(self->stream(index, offset), nullptr, nullptr, resources, true, nullptr, false, namespaces);
                    };
                    if (!dict->deferred.emplace(key, create).second) throw hresult_invalid_argument();
                }
            };
            entries(false);
            std::vector<hstring> eager;
            for (auto count = nodes.number(); count; --count) eager.push_back(string(nodes));
            if (version == 10) entries(true); // Older streams keep implicit style keys separately.
            if (nodes.number() || (version == 10 && nodes.number()) || nodes.number())
                throw hresult_not_implemented(L"Conditional XBF dictionary entries");
            for (auto const& key : eager) value.Lookup(box_value(key));
        }

        void style(Reader& nodes, xaml::Style const& value, Resources const& scope, markup::Namespaces const& namespaces)
        {
            auto index = deferred_stream(nodes);
            if (nodes.number() != 11) throw hresult_not_implemented(L"XBF style version");
            auto setters = value.Setters();
            for (auto count = nodes.number(); count; --count)
            {
                // Style_v3 stores a property reference and one payload per setter.
                // Inline values and offsets into the value stream may be interleaved.
                auto flags = nodes.number();
                if (flags > 255) throw hresult_invalid_argument();
                if (flags & 0x40)
                {
                    if (flags & 0xf) throw hresult_invalid_argument();
                    auto item = run(stream(index, nodes.number()), nullptr, nullptr, scope, true, nullptr, false, namespaces);
                    setters.Append(item.as<xaml::Setter>());
                    continue;
                }
                Identifier property{ nullptr };
                if (flags & 0x10) property = property_reference(nodes);
                else
                {
                    auto name = string(nodes);
                    auto owner = type_reference(nodes);
                    property = named_property(owner, name);
                    if (!property) throw hresult_not_implemented(L"Unknown XBF setter " + owner + L"." + name);
                }
                Object payload{ nullptr };
                hstring theme;
                switch (flags & 0x2f)
                {
                case 0x20: payload = constant(nodes); break;
                case 0x04: payload = box_value(string(nodes)); break;
                case 0x08:
                    payload = run(stream(index, nodes.number()), nullptr, nullptr, scope, true, nullptr, false, namespaces, property);
                    break;
                case 0x01: case 0x02:
                {
                    auto resource = stream(index, nodes.number());
                    auto kind = resource.read<uint8_t>();
                    if (kind != (flags & 1 ? 36 : 30)) throw hresult_invalid_argument();
                    if (member(resource.stable()) != xaml::implementation::Setter::ValueProperty()) throw hresult_invalid_argument();
                    auto key = constant(resource);
                    if (flags & 1) theme = unbox_value<hstring>(key);
                    payload = lookup(scope, key);
                    break;
                }
                default: throw hresult_invalid_argument();
                }
                auto item = make_self<xaml::implementation::Setter>();
                item->Property(property);
                if (!theme.empty())
                {
                    item->themeKey = theme;
                    item->fallback.set(payload);
                    item->Value(make<xaml::Data::implementation::BindingExpressionBase>());
                }
                else
                {
                    if (auto text = payload.try_as<hstring>())
                        payload = markup::syntax::typed_literal(markup::target_member(property).Type(), *text, baseUri);
                    auto value = converted_value(descriptor(property).xbfProperty, payload);
                    // Setter.Value is projected as an integer for FontWeight. The
                    // destination property receives the WinRT value type.
                    using Weight = winrt::Windows::UI::Text::FontWeight;
                    if (auto font = value.try_as<winrt::Windows::Foundation::IReference<Weight>>())
                        value = box_value(int32_t(font.Value().Weight));
                    item->Value(value);
                }
                setters.Append(item.as<xaml::Setter>());
            }
            if (nodes.number()) throw hresult_not_implemented(L"Conditional XBF style");
        }

        using State = xaml::implementation::VisualState;
        using Groups = xaml::implementation::VisualStateManager::Groups;

        static void expect(Reader& input, uint8_t tag)
        {
            auto actual = input.read<uint8_t>();
            if (actual != tag)
                throw hresult_not_implemented(L"XBF stream " + to_hstring(input.streamIndex) + L" expected node " +
                    to_hstring(tag) + L", found " + to_hstring(actual));
        }

        static void expect(Reader& input, uint8_t tag, uint16_t id)
        {
            expect(input, tag);
            auto actual = input.stable();
            if (actual != id)
                throw hresult_not_implemented(L"XBF stream " + to_hstring(input.streamIndex) + L" expected member " +
                    to_hstring(id) + L", found " + to_hstring(actual));
        }

        // Discrete keyframes at time zero are immediate state changes. Keep
        // theme keys unresolved until the transition has a target and theme.
        void storyboard(Reader input, State& state)
        {
            expect(input, 20, symbols::Storyboard);
            expect(input, 19, symbols::Storyboard_Children);
            while (!input.data.empty() && input.data.front() != 2)
            {
                State::Change change;
                expect(input, 20, symbols::ObjectAnimationUsingKeyFrames);
                expect(input, 26, symbols::Storyboard_TargetName);
                change.target = unbox_value<hstring>(constant(input));
                expect(input, 26, symbols::Storyboard_TargetProperty);
                change.property = unbox_value<hstring>(constant(input));
                expect(input, 19, symbols::ObjectAnimationUsingKeyFrames_KeyFrames);
                expect(input, 20, symbols::DiscreteObjectKeyFrame);
                expect(input, 27, symbols::ObjectKeyFrame_KeyTime);
                if (unbox_value<double>(constant(input)) != 0) throw hresult_not_implemented(L"Timed visual state keyframe");
                expect(input, 36, symbols::ObjectKeyFrame_Value);
                change.kind = State::Change::Kind::Theme;
                change.text = unbox_value<hstring>(constant(input));
                expect(input, 33);
                expect(input, 8);
                expect(input, 2);
                expect(input, 33);
                expect(input, 8);
                state.changes.push_back(std::move(change));
            }
            expect(input, 2);
            expect(input, 33);
        }

        void state_setter(Reader input, State& state)
        {
            expect(input, 20, symbols::Setter);
            expect(input, 27, symbols::Setter_Target);
            auto path = unbox_value<hstring>(constant(input));
            auto text = std::wstring_view(path);
            auto dot = text.find(L'.');
            if (dot == text.npos) throw hresult_invalid_argument();
            State::Change change;
            change.target = hstring(text.substr(0, dot));
            change.property = hstring(text.substr(dot + 1));
            change.setter = true;
            if (!input.data.empty() && input.data.front() == 20)
            {
                // The setter contains a markup extension, followed by a
                // SetValueFromMarkupExtension node for Setter.Value.
                auto start = input;
                expect(input, 20, symbols::Binding);
                auto binding = run(start, nullptr, nullptr, {}, true, &input).as<xaml::Data::Binding>();
                if (!binding.RelativeSource() || binding.RelativeSource().Mode() != xaml::Data::RelativeSourceMode::TemplatedParent ||
                    !binding.Path()) throw hresult_not_implemented(L"Visual state binding source");
                change.kind = State::Change::Kind::Binding;
                change.text = binding.Path().Path();
                expect(input, 32, symbols::Setter_Value);
                expect(input, 33);
                state.changes.push_back(std::move(change));
                return;
            }
            auto op = input.read<uint8_t>();
            if (op == 36) change.kind = State::Change::Kind::Theme;
            else if (op == 30) change.kind = State::Change::Kind::Static;
            else if (op != 26) throw hresult_not_implemented(L"Visual state setter value");
            if (input.stable() != symbols::Setter_Value) throw hresult_invalid_argument();
            change.text = unbox_value<hstring>(constant(input));
            expect(input, 33);
            state.changes.push_back(std::move(change));
        }

        void visual_states(Reader& input, Groups const& list, Resources const& scope)
        {
            auto index = deferred_stream(input);
            if (input.number() != 5) throw hresult_not_implemented(L"Visual state collection version");
            std::vector<uint32_t> owners;
            for (auto n = input.number(); n; --n) owners.push_back(input.number());
            std::vector<xaml::VisualState> states;
            if (input.number() != owners.size()) throw hresult_invalid_argument();
            for (size_t i = 0; i < owners.size(); ++i)
            {
                auto state = make_self<State>();
                state->name = string(input);
                state->resolve = [scope](hstring const& key) { return lookup(scope, box_value(key)); };
                auto offset = input.number();
                auto hasStoryboard = input.read<uint8_t>();
                if (hasStoryboard == 2)
                {
                    // Validate the offset now, but expand only a selected state.
                    auto start = stream(index, offset);
                    state->readStoryboard = [self = shared_from_this(), start, scope](State& owner, Control const& control)
                    {
                        auto original = owner.changes.size();
                        try { self->storyboard(start, owner); }
                        catch (hresult_not_implemented const&)
                        {
                            owner.changes.resize(original);
                            owner.Storyboard(self->run(start, nullptr, control, scope, true).as<xaml::Media::Animation::Storyboard>());
                        }
                    };
                }
                else if (hasStoryboard != 1) throw hresult_invalid_argument();
                for (auto n = input.number(); n; --n) state_setter(stream(index, input.number()), *state);
                // The writer stores compact adaptive qualifiers separately
                // from the object streams used by non-adaptive triggers.
                for (auto n = input.number(); n; --n)
                {
                    xaml::AdaptiveTrigger trigger;
                    auto fields = input.number();
                    if (fields % 2) throw hresult_invalid_argument(L"Truncated adaptive trigger");
                    for (; fields; fields -= 2)
                    {
                        auto flag = input.number();
                        auto minimum = int32_t(input.number());
                        if (flag == 1) trigger.MinWindowWidth(minimum);
                        else if (flag == 2) trigger.MinWindowHeight(minimum);
                        else throw hresult_invalid_argument(L"Invalid adaptive qualifier");
                    }
                    state->StateTriggers().Append(trigger);
                }
                auto readTriggers = [&]
                {
                    for (auto n = input.number(); n; --n)
                    {
                        auto value = run(stream(index, input.number()), nullptr, nullptr, scope, true);
                        state->StateTriggers().Append(value.as<xaml::StateTriggerBase>());
                    }
                };
                readTriggers();
                // Collection start/end offsets delimit the same objects.
                for (auto n = input.number(); n; --n) stream(index, input.number());
                readTriggers(); // StaticResource

                states.push_back(state.as<xaml::VisualState>());
            }
            std::vector<xaml::VisualStateGroup> groups;
            for (auto n = input.number(); n; --n)
            {
                auto group = make_self<xaml::implementation::VisualStateGroup>();
                group->name = string(input);
                auto dynamicTimelines = input.read<uint8_t>();
                if (dynamicTimelines != 1 && dynamicTimelines != 2) throw hresult_invalid_argument();
                stream(index, input.number());
                groups.push_back(group.as<xaml::VisualStateGroup>());
            }
            std::vector<xaml::VisualTransition> transitions;
            for (auto n = input.number(); n; --n)
            {
                xaml::VisualTransition transition;
                transition.To(string(input));
                transition.From(string(input));
                stream(index, input.number()); // deferred storyboard
                transitions.push_back(transition);
            }
            expect(input, 1); // no unexpected writer tokens
            std::set<uint32_t> assigned;
            auto assign = [&](uint32_t groupIndex, uint32_t transition)
            {
                if (assigned.insert(transition).second)
                    at(groups, groupIndex).Transitions().Append(at(transitions, transition));
            };
            for (auto n = input.number(); n; --n)
            {
                auto from = input.number(), to = input.number();
                auto which = input.number();
                auto group = at(owners, from == UINT32_MAX ? to : from);
                if (to != UINT32_MAX && group != at(owners, to)) throw hresult_invalid_argument();
                assign(group, which);
            }
            auto defaults = input.number();
            for (uint32_t i = 0; i < defaults; ++i)
            {
                auto which = input.number();
                if (which != UINT32_MAX) assign(i, which);
            }
            stream(index, input.number());
            for (auto n = input.number(); n; --n) string(input);
            for (size_t i = 0; i < states.size(); ++i) at(groups, owners[i]).States().Append(states[i]);
            for (auto const& group : groups) list.Append(group);
        }

        Object constant(Reader& reader)
        {
            switch (reader.read<uint8_t>())
            {
            case 1: return box_value(false);
            case 2: return box_value(true);
            case 3: return box_value(double(reader.read<float>()));
            case 4: return box_value(reader.read<int32_t>());
            case 5: return box_value(string(reader));
            case 6: return box_value(xaml::Thickness{ reader.read<float>(), reader.read<float>(),
                reader.read<float>(), reader.read<float>() });
            case 7:
            {
                auto unit = reader.read<uint32_t>();
                auto value = reader.read<float>();
                if (unit > uint32_t(xaml::GridUnitType::Star) || !std::isfinite(value) || value < 0)
                    throw hresult_invalid_argument(L"Invalid XBF grid length");
                return box_value(xaml::GridLength{ value, xaml::GridUnitType(unit) });
            }
            case 8:
            {
                auto argb = reader.read<uint32_t>();
                return box_value(winrt::Windows::UI::Color{
                    uint8_t(argb >> 24), uint8_t(argb >> 16), uint8_t(argb >> 8), uint8_t(argb) });
            }
            case 9: return box_value(reader.text());
            case 10: return box_value(hstring{});
            case 11:
            {
                auto type = reader.read<uint16_t>();
                return enum_value(type, reader.read<uint32_t>());
            }
            default: throw hresult_not_implemented(L"XBF constant");
            }
        }

        void load(Object const& component, Reader file)
        {
            if (file.read<uint32_t>() != 0x00464258) throw hresult_invalid_argument();
            auto metadata = file.read<uint32_t>();
            auto body = file.read<uint32_t>();
            auto data = file.take(metadata);
            Reader meta{ data };
            Reader streams{ file.take(body) };
            if (meta.read<uint32_t>() != 2) throw hresult_not_implemented(L"XBF version");
            auto minor = meta.read<uint32_t>();
            read_metadata(meta, minor, data);
            if (!types.empty())
            {
                auto resolver = component.try_as<Provider>();
                if (!resolver) resolver = xaml::implementation::Application::Current().try_as<Provider>();
                if (resolver) provider = resolver;
            }

            auto count = streams.read<uint32_t>();
            if (!count || count > streams.data.size() / 8) throw hresult_invalid_argument();
            Reader offsets{ streams.take(size_t(count) * 8) };
            uint32_t previous{};
            for (uint32_t i = 0; i < count; ++i)
            {
                auto first = offsets.read<uint32_t>();
                auto lines = offsets.read<uint32_t>();
                if (first < previous || lines <= first || lines > streams.data.size()) throw hresult_invalid_argument();
                auto data = streams.data.subspan(first, lines - first);
                programs.emplace_back(data.begin(), data.end());
                previous = lines;
            }
            eventRoot = weak_connector(component.try_as<Connector>());
            if (run(stream(0), component, nullptr, {}, false) != component) throw hresult_invalid_argument();
        }

        Object run(Reader nodes, Object const& component, Control const& parent, Resources const& outer, bool single, Reader* remaining = nullptr,
            bool templateScope = false, markup::Namespaces namespaces = {}, Identifier const& styleProperty = nullptr,
            Connector const& parentBindings = nullptr, Connector bindings = nullptr)
        {
            auto connector = component ? component.try_as<Connector>() : eventRoot.get();
            std::optional<uint16_t> componentType;
            std::vector<std::pair<size_t, markup::Namespaces>> scopes;
            markup::Namespaces extensionNamespaces;
            std::vector<Object> stack;
            auto scope_root = [&]
            {
                if (stack.empty()) throw hresult_invalid_argument();
                return get_self<xaml::implementation::FrameworkElement>(stack.front().as<Element>());
            };
            Object pending{ nullptr };
            auto current = [&]() -> Object
            {
                if (stack.empty()) throw hresult_invalid_argument();
                return stack.back();
            };
            // A UID belongs to one instance, not to its children or to the
            // namespace scope. Retain replacements only until EndInit.
            using Schema = markup::syntax::Schema;
            struct Replacements
            {
                size_t depth;
                Schema::Localized values;
            };
            std::vector<Replacements> localized;
            auto replaced = [&](uint16_t id)
            {
                if (localized.empty() || localized.back().depth != stack.size() || localized.back().values.empty()) return false;
                auto field = member_info(id);
                return field && localized.back().values.contains(Schema::member_key(field));
            };
            auto finish = [&]
            {
                if (localized.empty() || localized.back().depth != stack.size()) return;
                auto target = current();
                for (auto const& [name, entry] : localized.back().values)
                {
                    auto const& [field, text] = entry;
                    field.SetValue(target, member_value(target, field, box_value(text)));
                }
                localized.pop_back();
            };
            auto leave_scope = [&]
            {
                if (!scopes.empty() && scopes.back().first == stack.size())
                {
                    namespaces = std::move(scopes.back().second);
                    scopes.pop_back();
                }
            };
            uint32_t offset{};
            uint8_t op{};
            while (!nodes.data.empty()) try
            {
                offset = static_cast<uint32_t>(programs[nodes.streamIndex].size() - nodes.data.size());
                op = nodes.read<uint8_t>();
                switch (op)
                {
                case 3: case 18: // AddNamespace, PushScopeAddNamespace
                {
                    if (op == 18) scopes.emplace_back(stack.size(), namespaces);
                    auto uri = nodes.read<uint16_t>();
                    auto prefix = nodes.text();
                    namespaces[prefix] = at(uris, uri);
                    break;
                }
                case 11: // CheckPeerType
                    if (nodes.text() != get_class_name(component)) throw hresult_invalid_argument();
                    break;
                case 23: // CreateTypeBeginInit after a namespace scope
                case 20: // PushScopeCreateTypeBeginInit
                {
                    auto type = nodes.read<uint16_t>();
                    if (type == (0x8000 | symbols::NullExtension))
                    {
                        // x:Null has no projected instance. The consuming member or
                        // dictionary receives a local null, never an unset value.
                        auto end = nodes.read<uint8_t>();
                        if (end != 33 && end != 40) throw hresult_invalid_argument(L"Invalid x:Null");
                        leave_scope();
                        if (single && stack.empty())
                        {
                            if (remaining) *remaining = nodes;
                            return nullptr;
                        }
                        if (stack.empty()) throw hresult_invalid_argument();
                        pending = nullptr;
                        break;
                    }
                    if (op == 23 && stack.empty() && component)
                    {
                        componentType = type;
                        if (auto element = component.try_as<Element>())
                            get_self<xaml::implementation::FrameworkElement>(element)->baseUri = baseUri;
                        stack.push_back(component);
                        break;
                    }
                    if (!(type & 0x8000)) stack.push_back(construct_local(type));
                    else if ((type & 0x7fff) == symbols::CustomResource)
                    {
                        // The internal XBF extension has only a key and no projected runtime class.
                        auto tag = nodes.read<uint8_t>();
                        if ((tag != 26 && tag != 27) || nodes.stable() != symbols::CustomResource_ResourceKey)
                            throw hresult_invalid_argument(L"Invalid CustomResource key");
                        auto key = unbox_value<hstring>(constant(nodes));
                        expect(nodes, 33);
                        if (single && stack.empty() && styleProperty)
                            return markup::custom_resource(key, nullptr, markup::target_member(styleProperty));
                        expect(nodes, 32);
                        auto id = nodes.read<uint16_t>();
                        if (replaced(id)) { leave_scope(); break; }
                        auto target = current();
                        auto setter = target.try_as<xaml::Setter>();
                        if (setter && setter.Property() && id == (0x8000 | symbols::Setter_Value))
                            set(target, id, markup::custom_resource(key, nullptr, markup::target_member(setter.Property())));
                        else set(target, id, markup::custom_resource(key, target, member_info(id)));
                        leave_scope();
                    }
                    else if ((type & 0x7fff) == symbols::TemplateBinding)
                    {
                        if (!parent) throw hresult_invalid_argument();
                        expect(nodes, 27, symbols::TemplateBinding_Property);
                        auto name = unbox_value<hstring>(constant(nodes));
                        expect(nodes, 33);
                        expect(nodes, 32);
                        auto id = nodes.read<uint16_t>();
                        if (!replaced(id))
                        {
                            auto source = find_property(parent, name);
                            if (!source)
                            {
                                markup::syntax::Scope scope{ namespaces };
                                scope.prefixes.try_emplace(hstring{}, hstring(markup::syntax::presentation));
                                auto field = Schema{ provider.get() }.property_path(scope, name, get_class_name(parent));
                                if (auto key = Schema::descriptor_for(field)) source = property(*key);
                            }
                            if (!source) throw hresult_invalid_argument(L"Unknown template property " + name);
                            template_binding(parent, current(), id, source);
                        }
                        leave_scope();
                    }
                    else if ((type & 0x7fff) == symbols::DeferredElement)
                    {
                        expect(nodes, 15);
                        auto index = deferred_stream(nodes);
                        if (nodes.number() != 9) throw hresult_not_implemented(L"Deferred element version");
                        auto name = string(nodes);
                        if (nodes.number()) throw hresult_not_implemented(L"Deferred element properties");
                        auto realize = nodes.read<uint8_t>();
                        if (realize != 1 && realize != 2) throw hresult_invalid_argument();
                        expect(nodes, 33);
                        expect(nodes, 8);
                        auto children = current().as<xaml::Controls::UIElementCollection>();
                        auto scope = dictionaries(stack, outer);
                        auto resolve = [self = shared_from_this(), index, scope, namespaces, items = make_weak(children),
                            connection = weak_connector(bindings), owner = make_weak(parent), position = children.Size(), realized = std::make_shared<weak_ref<Visual>>()]() -> Object
                        {
                            if (auto child = realized->get()) return child;
                            auto list = items.get();
                            if (!list) return nullptr;
                            auto child = self->run(self->stream(index), nullptr, owner.get(), scope, true, nullptr, false, namespaces, nullptr, nullptr, connection.get()).as<Visual>();
                            *realized = child;
                            if (auto element = child.try_as<Element>())
                                get_self<xaml::implementation::FrameworkElement>(element)->defer = [items, realized]
                                {
                                    auto list = items.get();
                                    auto child = realized->get();
                                    uint32_t index{};
                                    if (!list || !child || !list.IndexOf(child, index)) throw hresult_invalid_argument();
                                    *realized = {};
                                    try { list.RemoveAt(index); }
                                    catch (...) { *realized = child; throw; }
                                };
                            try { list.InsertAt(std::min(position, list.Size()), child); }
                            catch (...) { *realized = {}; throw; }
                            return child;
                        };
                        leave_scope();
                        if (realize == 2) resolve();
                        if (!scope_root()->namedObjects.emplace(name, std::move(resolve)).second) throw hresult_invalid_argument();
                    }
                    else stack.push_back(activate(type & 0x7fff));
                    if (!stack.empty())
                        if (auto element = stack.back().try_as<Element>())
                            get_self<xaml::implementation::FrameworkElement>(element)->baseUri = baseUri;
                    break;
                }
                case 21: case 22: case 24: case 25: // Constant or type-converted value
                {
                    stack.push_back(scalar_value(nodes));
                    break;
                }
                case 4: // PushConstant without a type token
                    pending = constant(nodes);
                    break;
                case 19: // PushScopeGetValue
                {
                    stack.push_back(get(current(), nodes.read<uint16_t>()));
                    break;
                }
                case 12:
                {
                    auto id = unbox_value<int32_t>(constant(nodes));
                    auto target = current();
                    if (connector) connector.Connect(id, target);
                    if (!bindings && stack.front() == target)
                        bindings = binding_connector(connector, parentBindings, id, target);
                    if (bindings) bindings.Connect(id, target);
                    if (!connector && !bindings) throw hresult_no_interface();
                    if (auto control = target.try_as<xaml::Controls::ControlTemplate>())
                        get_self<xaml::Controls::implementation::ControlTemplate>(control)->connectionId = id;
                    break;
                }
                case 13:
                {
                    auto name = unbox_value<hstring>(constant(nodes));
                    if (auto element = current().try_as<xaml::FrameworkElement>())
                    {
                        element.Name(name);
                        // A nested control can reparent this object into its own
                        // template. Lookup still belongs to the declaring scope.
                        if ((parent || templateScope) && stack.front() != element)
                        {
                            auto weak = make_weak(element);
                            if (!scope_root()->namedObjects.emplace(name, [weak, name]() -> Object
                            {
                                auto item = weak.get();
                                return item && item.Name() == name ? item : nullptr;
                            }).second) throw hresult_invalid_argument(L"Duplicate template name " + name);
                        }
                    }
                    // Named styles and templates in dictionaries are indexed by
                    // their deferred entries and have no FrameworkElement.Name.
                    else if (!current().try_as<xaml::FrameworkTemplate>() && !current().try_as<xaml::Style>())
                    {
                        if (auto text = current().try_as<xaml::Documents::TextElement>())
                            get_self<xaml::Documents::implementation::TextElement>(text)->name = name;
                        else if (auto flyout = current().try_as<xaml::Controls::Primitives::FlyoutBase>())
                            get_self<xaml::Controls::Primitives::implementation::FlyoutBase>(flyout)->xamlName = name;
                        else if (auto state = current().try_as<xaml::VisualState>())
                            get_self<xaml::implementation::VisualState>(state)->name = name;
                        else if (auto group = current().try_as<xaml::VisualStateGroup>())
                            get_self<xaml::implementation::VisualStateGroup>(group)->name = name;
                        else if (auto storyboard = current().try_as<xaml::Media::Animation::Storyboard>())
                            get_self<xaml::Media::Animation::implementation::Storyboard>(storyboard)->set_xaml_name(name);
                        if (stack.front().try_as<Element>() && current().try_as<xaml::DependencyObject>())
                        {
                            auto weak = make_weak(current().as<xaml::DependencyObject>());
                            if (!scope_root()->namedObjects.emplace(name, [weak] { return weak.get(); }).second)
                                throw hresult_invalid_argument();
                        }
                    }
                    break;
                }
                case 14: // GetResourcePropertyBag
                {
                    auto uid = unbox_value<hstring>(constant(nodes));
                    if (!current() || uid.empty() || (!localized.empty() && localized.back().depth == stack.size()))
                        throw hresult_invalid_argument(L"Invalid x:Uid");
                    if (!resourceBase.empty())
                        uid = winrt::Windows::Foundation::Uri(resourceBase, uid).AbsoluteUri();
                    Schema schema{ provider.get() };
                    auto info = schema.lookup(get_class_name(current()));
                    if (!info && stack.size() == 1 && componentType)
                    {
                        auto id = *componentType;
                        info = id & 0x8000 ? markup::resolve(type_name(id & 0x7fff)) : local_type(id);
                    }
                    if (!info) throw hresult_invalid_argument(L"Cannot resolve owner for x:Uid '" + uid + L"'");
                    markup::syntax::Scope scope{ namespaces };
                    scope.prefixes.try_emplace(hstring{}, hstring(markup::syntax::presentation));
                    localized.push_back({ stack.size(), schema.localized(info, scope, uid) });
                    break;
                }
                case 15: // SetCustomRuntimeData
                    if (auto owner = current().try_as<xaml::Style>()) style(nodes, owner, dictionaries(stack, outer), namespaces);
                    else if (auto groups = current().try_as<Groups>()) visual_states(nodes, groups, dictionaries(stack, outer));
                    else dictionary(nodes, current().as<Dictionary>(), dictionaries(stack, outer), namespaces);
                    break;
                case 17: // SetDeferredProperty on a framework template.
                {
                    nodes.stable();
                    auto index = deferred_stream(nodes);
                    auto scope = dictionaries(stack, outer);
                    // Keep the declaring namescope weak. Each template instance owns its own connector.
                    auto create = [self = shared_from_this(), index, scope, namespaces, outerBindings = weak_connector(bindings),
                        source = make_weak(current().try_as<xaml::Controls::ControlTemplate>())](Control const& control)
                    {
                        auto ancestor = outerBindings.get();
                        Connector instance{ nullptr };
                        if (control)
                            if (auto owner = source.get())
                            {
                                auto id = get_self<xaml::Controls::implementation::ControlTemplate>(owner)->connectionId;
                                if (id != -1)
                                {
                                    auto component = xaml::Markup::XamlBindingHelper::GetDataTemplateComponent(control);
                                    instance = component.try_as<Connector>();
                                    if (!instance) instance = binding_connector(self->eventRoot.get(), ancestor, id, control);
                                }
                            }
                        return self->run(self->stream(index), nullptr, control, scope, false, nullptr, true,
                            namespaces, nullptr, ancestor, instance).as<Visual>();
                    };
                    if (auto control = current().try_as<xaml::Controls::ControlTemplate>())
                        get_self<xaml::Controls::implementation::ControlTemplate>(control)->build = create;
                    else if (auto data = current().try_as<xaml::DataTemplate>())
                        get_self<xaml::implementation::DataTemplate>(data)->build = [create] { return create(nullptr); };
                    else if (auto panel = current().try_as<xaml::Controls::ItemsPanelTemplate>())
                        get_self<xaml::Controls::implementation::ItemsPanelTemplate>(panel)->build =
                            [create] { return create(nullptr).as<xaml::Controls::Panel>(); };
                    else throw hresult_invalid_argument(L"Unexpected deferred template owner");
                    break;
                }
                case 26: case 27:
                {
                    auto id = nodes.read<uint16_t>();
                    auto value = constant(nodes);
                    if (replaced(id)) break;
                    auto target = current();
                    if (op == 27 && (value.try_as<hstring>() || value.try_as<double>()))
                        value = member_value(target, member_info(id), value);
                    set(target, id, value);
                    break;
                }
                case 28:
                {
                    auto id = nodes.read<uint16_t>();
                    auto source = nodes.read<uint16_t>();
                    if (!replaced(id)) set(current(), id, property_reference(source));
                    break;
                }
                case 29:
                {
                    auto id = nodes.read<uint16_t>();
                    auto name = type_reference(nodes);
                    if (replaced(id)) break;
                    if (id & 0x8000) set_type(current(), id & 0x7fff, name);
                    else set(current(), id, box_value(markup::syntax::type_name(name)));
                    break;
                }
                case 30:
                {
                    auto id = nodes.read<uint16_t>();
                    auto key = constant(nodes);
                    if (!replaced(id))
                    {
                        auto target = current();
                        auto field = member_info(id);
                        auto value = lookup(dictionaries(stack, outer), key);
                        auto type = field ? field.Type() : nullptr;
                        if (type && (type.FullName() == name_of<xaml::Duration>() ||
                            type.FullName() == name_of<xaml::Media::Animation::KeyTime>()))
                            value = member_value(target, field, value);
                        set(target, id, value);
                    }
                    break;
                }
                case 31:
                {
                    if (!parent) throw hresult_invalid_argument();
                    auto target = nodes.read<uint16_t>();
                    auto source = nodes.read<uint16_t>();
                    if (!replaced(target)) template_binding(parent, current(), target, property_reference(source));
                    break;
                }
                case 32: // SetValueFromMarkupExtension
                {
                    auto id = nodes.read<uint16_t>();
                    if (replaced(id)) { pending = nullptr; break; }
                    if (!pending) { set(current(), id, nullptr); break; }
                    auto field = member_info(id);
                    if (pending.try_as<xaml::Markup::IMarkupExtension>())
                        pending = markup::provide_value(pending, current(), field, stack.front(),
                            baseUri, provider.get(), extensionNamespaces);
                    if (auto binding = pending.try_as<xaml::Data::BindingBase>(); binding && field && field.IsDependencyProperty() &&
                        field.Type().FullName() != name_of<xaml::Data::BindingBase>() && field.Type().FullName() != name_of<xaml::Data::Binding>())
                    {
                        auto target = current().as<xaml::DependencyObject>();
                        auto dp = property_reference(id, target);
                        if (auto element = target.try_as<Element>())
                        {
                            get_self<xaml::implementation::FrameworkElement>(element)->templatedParent = parent;
                            element.SetBinding(dp, binding);
                        }
                        else get_self<xaml::implementation::DependencyObject>(target)->bind(dp, binding, parent);
                    }
                    else set(current(), id, pending);
                    pending = nullptr;
                    break;
                }
                case 34: case 35: // ProvideStaticResourceValue, ProvideThemeResourceValue
                    pending = lookup(dictionaries(stack, outer), constant(nodes));
                    if (single && stack.empty())
                    {
                        if (remaining) *remaining = nodes;
                        return pending;
                    }
                    break;
                case 36:
                {
                    auto id = nodes.read<uint16_t>();
                    auto key = unbox_value<hstring>(constant(nodes));
                    if (replaced(id)) break;
                    if (auto binding = current().try_as<xaml::Data::Binding>(); binding && id == (0x8000 | symbols::Binding_Source))
                    {
                        get_self<xaml::Data::implementation::Binding>(binding)->themeSource = key;
                        break;
                    }
                    if (auto setter = current().try_as<xaml::Setter>(); setter && id == (0x8000 | symbols::Setter_Value))
                    {
                        auto item = get_self<xaml::implementation::Setter>(setter);
                        item->themeKey = key;
                        item->fallback.set(lookup(dictionaries(stack, outer), box_value(key)));
                        item->Value(make<xaml::Data::implementation::BindingExpressionBase>());
                        break;
                    }
                    if (!(id & 0x8000) && !local_member(id).IsDependencyProperty())
                    {
                        set(current(), id, lookup(dictionaries(stack, outer), box_value(key)));
                        break;
                    }
                    auto dp = property_reference(id, current());
                    using Framework = xaml::implementation::FrameworkElement;
                    if (auto element = current().try_as<Element>())
                        get_self<Framework>(element)->SetThemeResourceBinding(dp, key);
                    else
                    {
                        // Objects such as column definitions inherit the enclosing
                        // element's resource scope without becoming visual children.
                        Element scope{ nullptr };
                        for (auto it = stack.rbegin(); it != stack.rend() && !scope; ++it)
                            scope = it->try_as<Element>();
                        auto target = current().as<xaml::DependencyObject>();
                        auto& property = descriptor(dp);
                        if (scope)
                        {
                            auto owner = get_self<Framework>(scope);
                            owner->resourceTargets.push_back({ make_weak(target), &property, key });
                            owner->refresh_resources();
                        }
                        else target.SetValue(dp, converted_value(property.xbfProperty,
                            lookup(dictionaries(stack, outer), box_value(key))));
                    }
                    break;
                }
                case 33:
                    finish();
                    pending = current();
                    if (pending.try_as<xaml::Markup::IMarkupExtension>()) extensionNamespaces = namespaces;
                    stack.pop_back();
                    leave_scope();
                    if (single && stack.empty())
                    {
                        if (remaining) *remaining = nodes;
                        return pending;
                    }
                    break;
                case 2: current(); finish(); stack.pop_back(); leave_scope(); break;
                case 10: // AddToDictionaryWithKey
                {
                    auto owner = current();
                    auto key = constant(nodes);
                    if (auto map = owner.try_as<winrt::Windows::Foundation::Collections::IMap<Object, Object>>())
                        map.Insert(key, pending);
                    else
                    {
                        auto info = Schema{ provider.get() }.lookup(get_class_name(owner));
                        if (!info || !info.IsDictionary()) throw hresult_invalid_argument(L"XBF dictionary type");
                        info.AddToMap(owner, key, pending);
                    }
                    pending = nullptr;
                    break;
                }
                case 8:
                {
                    auto list = current();
                    if (!markup::populate(list, pending))
                    {
                        auto info = Schema{ provider.get() }.lookup(get_class_name(list));
                        if (!info || !info.IsCollection()) throw hresult_invalid_argument(L"XBF collection element type");
                        info.AddToVector(list, pending);
                    }
                    pending = nullptr;
                    break;
                }
                case 7:
                {
                    auto id = nodes.read<uint16_t>();
                    if (!replaced(id)) set(current(), id, pending);
                    pending = nullptr;
                    break;
                }
                default: throw hresult_not_implemented(L"Unsupported XBF node");
                }
            }
            catch (hresult_error const& error)
            {
                throw hresult_error(error.code(), L"XBF stream " + to_hstring(nodes.streamIndex) + L" byte " +
                    to_hstring(offset) + L" node " + to_hstring(op) + L" / " + error.message());
            }
            if (!stack.empty() || !pending) throw hresult_invalid_argument();
            return pending;
        }
    };
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace
    {
        constexpr size_t maxXbfSize = 64 * 1024 * 1024;
        namespace mrt = winrt::Microsoft::Windows::ApplicationModel::Resources;

        std::vector<uint8_t> read_xbf(std::wstring const& file)
        {
            std::ifstream stream(file.c_str(), std::ios::binary | std::ios::ate);
            if (!stream) throw hresult_error(HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND));
            std::streamoff size = stream.tellg();
            if (size < 0 || static_cast<uint64_t>(size) > maxXbfSize) throw hresult_invalid_argument();
            std::vector<uint8_t> bytes(static_cast<size_t>(size));
            stream.seekg(0);
            if (!stream.read(reinterpret_cast<char*>(bytes.data()), bytes.size())) throw hresult_invalid_argument();
            return bytes;
        }

        mrt::ResourceCandidate find_xbf(std::wstring const& path)
        {
            auto name = L"Files" + hstring(path);
            if (auto candidate = mux::runtime::file_resource(name)) return candidate;

            auto end = path.find(L'/', 1);
            if (end == path.npos) return nullptr;
            std::wstring_view component(path.data() + 1, end - 1);
            auto is_component = [&](std::wstring_view expected)
            {
                return CompareStringOrdinal(component.data(), static_cast<int>(component.size()),
                    expected.data(), static_cast<int>(expected.size()), TRUE) == CSTR_EQUAL;
            };
            auto tabular = is_component(L"Microsoft.UI.Xaml.Controls.Tabular");
            if (!tabular && !is_component(L"Microsoft.UI.Xaml")) return nullptr;
            try
            {
                auto manager = mux::runtime::framework_resource_manager(tabular);
                return manager ? manager.MainResourceMap().TryGetValue(name) : nullptr;
            }
            catch (hresult_error const& error)
            {
                if (error.code() == E_OUTOFMEMORY) throw;
                return nullptr;
            }
        }
    }

    void FrameworkElement::DeferTree(Xaml::DependencyObject const& value)
    {
        auto element = value.try_as<Xaml::FrameworkElement>();
        if (!element) throw hresult_invalid_argument();
        auto owner = get_self<FrameworkElement>(element);
        owner->tracking.check_thread();
        auto action = std::exchange(owner->defer, {});
        if (!action) throw hresult_invalid_argument();
        try { action(); }
        catch (...) { owner->defer = std::move(action); throw; }
    }

    mux::runtime::Object Setter::resolved_value()
    {
        if (!themeKey.empty()) return fallback.get();
        return mux::runtime::converted_value(mux::runtime::descriptor(Property()).xbfProperty, Value());
    }

    void Application::LoadComponent(IInspectable const& component, Uri const& uri,
        Controls::Primitives::ComponentResourceLocation location)
    {
        if (!component || !uri || uri.SchemeName() != L"ms-appx" || !uri.Host().empty())
            throw hresult_invalid_argument();
        std::wstring path(uri.Path());
        if (path.empty() || path.front() != L'/' || !path.ends_with(L".xaml") ||
            path.find(L"..") != path.npos || path.find_first_of(L"\\:%") != path.npos ||
            path.find(L"//") != path.npos) throw hresult_invalid_argument();
        auto loader = std::make_shared<mux::runtime::Xbf>();
        loader->baseUri = uri;
        if (location == Controls::Primitives::ComponentResourceLocation::Nested)
            if (auto end = path.find(L'/', 1); end != path.npos)
                loader->resourceBase = L"ms-resource://" + hstring(path.substr(0, end)) + L"/Resources/";

        auto xbfPath = path.substr(0, path.size() - 5) + L".xbf";
        auto load = [&](std::span<uint8_t const> bytes)
        {
            mux::runtime::XamlLoadTrace trace(uri);
            loader->load(component, { bytes });
        };
        if (auto candidate = find_xbf(xbfPath))
        {
            if (candidate.Kind() == mrt::ResourceCandidateKind::EmbeddedData)
            {
                auto bytes = candidate.ValueAsBytes();
                if (bytes.size() > maxXbfSize) throw hresult_invalid_argument();
                load({ bytes.data(), bytes.size() });
                return;
            }
            if (candidate.Kind() == mrt::ResourceCandidateKind::FilePath)
            {
                auto bytes = read_xbf(std::wstring(candidate.ValueAsString()));
                load(bytes);
                return;
            }
        }

        wchar_t buffer[32768];
        auto length = GetModuleFileNameW(nullptr, buffer, ARRAYSIZE(buffer));
        if (!length || length >= ARRAYSIZE(buffer)) throw_last_error();
        std::wstring file(buffer, length);
        file.resize(file.find_last_of(L'\\'));
        auto bytes = read_xbf(file + xbfPath);
        load(bytes);
    }
}
