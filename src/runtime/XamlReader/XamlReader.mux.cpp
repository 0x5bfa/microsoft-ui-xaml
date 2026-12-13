// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "XamlReader.mux.h"
#include "Syntax.h"
#include "controls/Control/Control.mux.h"
#include "controls/ControlTemplate/ControlTemplate.mux.h"
#include "controls/ItemsPanelTemplate/ItemsPanelTemplate.mux.h"
#include "runtime/Application/Application.mux.h"
#include "runtime/Binding/Binding.mux.h"
#include "runtime/CustomXamlResourceLoader/CustomXamlResourceLoader.mux.h"
#include "runtime/DataTemplate/DataTemplate.mux.h"
#include "runtime/FrameworkElement/FrameworkElement.mux.h"
#include "runtime/ResourceDictionary/ResourceDictionary.mux.h"
#include "runtime/Setter/Setter.mux.h"
#include "runtime/TextElement/TextElement.mux.h"
#include "runtime/VisualState/VisualState.mux.h"
#include "runtime/VisualStateGroup/VisualStateGroup.mux.h"
#include <winrt/Microsoft.UI.Xaml.Documents.h>

namespace mux::runtime::markup::syntax
{
    using namespace winrt;

    namespace
    {
        using Element = xaml::FrameworkElement;
        using Framework = xaml::implementation::FrameworkElement;
        using Control = xaml::Controls::Control;
        using Dictionary = xaml::ResourceDictionary;
        using Resources = std::vector<weak_ref<Dictionary>>;
        using Uri = winrt::Windows::Foundation::Uri;
        using Map = winrt::Windows::Foundation::Collections::IMap<Object, Object>;

        struct Builder : Schema
        {
            Position& position;
            bool validate;
            Uri base{ L"ms-appx:///" };
            Resources outer;
            Control parent{ nullptr };
            hstring templateType;
            std::vector<Object> stack;
            std::set<hstring> names;

            Builder(Provider const& metadata, Position& where, bool initial) :
                Schema{ metadata }, position(where), validate(initial) {}

            Resources dictionaries() const
            {
                auto result = outer;
                for (auto const& item : stack)
                {
                    auto dictionary = item.try_as<Dictionary>();
                    if (auto element = item.try_as<Element>())
                        dictionary = get_self<Framework>(element)->resources.get();
                    if (dictionary && !get_self<xaml::implementation::ResourceDictionary>(dictionary)->themeMap)
                        result.emplace_back(dictionary);
                }
                return result;
            }

            Object resource(hstring const& name) const
            {
                auto key = box_value(name);
                auto scope = dictionaries();
                for (auto it = scope.rbegin(); it != scope.rend(); ++it)
                    if (auto dict = it->get())
                        if (auto source = get_self<xaml::implementation::ResourceDictionary>(dict)->find(key))
                            return source.Lookup(key);
                using App = xaml::implementation::Application;
                if (auto app = App::Current(); app && app.Resources().HasKey(key)) return app.Resources().Lookup(key);
                if (auto system = App::system_resources(); system && system.HasKey(key)) return system.Lookup(key);
                throw hresult_invalid_argument(L"Missing resource '" + name + L"'");
            }

            void register_name(Object const& target, hstring const& name)
            {
                if (name.empty() || !names.insert(name).second)
                    throw hresult_invalid_argument(L"Invalid or duplicate name '" + name + L"'");
                if (auto element = target.try_as<Element>()) element.Name(name);
                else if (auto text = target.try_as<xaml::Documents::TextElement>())
                    get_self<xaml::Documents::implementation::TextElement>(text)->name = name;
                else if (auto state = target.try_as<xaml::VisualState>())
                    get_self<xaml::implementation::VisualState>(state)->name = name;
                else if (auto group = target.try_as<xaml::VisualStateGroup>())
                    get_self<xaml::implementation::VisualStateGroup>(group)->name = name;
                else if (auto type = lookup(get_class_name(target)))
                    if (auto member = type.GetMember(L"Name"); member && !member.IsReadOnly())
                        member.SetValue(target, box_value(name));
                auto root = stack.front().try_as<Element>();
                if (root && root != target && target.try_as<xaml::DependencyObject>())
                {
                    auto weak = make_weak(target);
                    get_self<Framework>(root)->namedObjects.emplace(name, [weak, name]() -> Object
                    {
                        auto current = weak.get();
                        if (auto element = current.try_as<Element>(); element && element.Name() != name) return nullptr;
                        return current;
                    });
                }
            }

            Identifier identifier(Member const& member, Object const& target = nullptr) const
            {
                if (auto key = descriptor_for(member)) return property(*key);
                if (target && member.IsDependencyProperty())
                    if (auto id = find_property(target, member.Name())) return id;
                throw hresult_invalid_argument(L"Expected dependency property '" + member.Name() + L"'");
            }

            Member property_path(Scope const& scope, Text name, hstring const& defaultOwner) const
            {
                if (name.starts_with(L'(') && name.ends_with(L')')) name = name.substr(1, name.size() - 2);
                auto dot = name.find(L'.');
                auto owner = dot == Text::npos ? defaultOwner : full_name(scope, name.substr(0, dot));
                if (auto type = lookup(owner))
                    if (auto result = type.GetMember(hstring(name.substr(dot == Text::npos ? 0 : dot + 1)))) return result;
                throw hresult_invalid_argument(L"Unknown property '" + hstring(name) + L"'");
            }

            hstring style_type() const
            {
                for (auto it = stack.rbegin(); it != stack.rend(); ++it)
                    if (auto style = it->try_as<xaml::Style>()) return style.TargetType().Name;
                return {};
            }

            Object convert(Type const& type, hstring const& text, Scope const& scope) const
            {
                if (!type) throw hresult_invalid_argument();
                auto name = type.FullName();
                if (name == name_of<TypeName>()) return box_value(type_name(full_name(scope, trim(text))));
                if (name == name_of<Identifier>()) return identifier(property_path(scope, trim(text), style_type()));
                if (name == name_of<Uri>()) return Uri(base.AbsoluteUri(), text);
                if (name == name_of<xaml::TargetPropertyPath>())
                {
                    xaml::TargetPropertyPath path;
                    path.Path(xaml::PropertyPath(text));
                    return path;
                }
                if (Text(name).find(L'.') != Text::npos && !Text(name).starts_with(L"Microsoft.UI.") &&
                    !Text(name).starts_with(L"Windows.")) return type.CreateFromString(text);
                return literal(type.UnderlyingType(), text);
            }

            void assign(Object const& target, Member const& member, Object const& value)
            {
                if (auto binding = value.try_as<xaml::Data::BindingBase>(); binding && member.IsDependencyProperty() &&
                    member.Type().FullName() != name_of<xaml::Data::BindingBase>() && member.Type().FullName() != name_of<xaml::Data::Binding>())
                {
                    auto dp = identifier(member, target);
                    if (auto element = target.try_as<Element>())
                    {
                        get_self<Framework>(element)->templatedParent = parent;
                        element.SetBinding(dp, binding);
                    }
                    else get_self<xaml::implementation::DependencyObject>(target.as<xaml::DependencyObject>())->bind(dp, binding, parent);
                    return;
                }
                if (descriptor_for(member) == &Framework::StyleDescriptor)
                    get_self<Framework>(target.as<Element>())->set_parsed_style(value);
                else member.SetValue(target, value);
            }

            void theme(Object const& target, Member const& member, hstring const& key)
            {
                if (auto binding = target.try_as<xaml::Data::Binding>(); binding && member.Name() == L"Source")
                {
                    get_self<xaml::Data::implementation::Binding>(binding)->themeSource = key;
                    return;
                }
                if (auto setter = target.try_as<xaml::Setter>(); setter && member.Name() == L"Value")
                {
                    auto impl = get_self<xaml::implementation::Setter>(setter);
                    impl->themeKey = key;
                    impl->fallback.set(resource(key));
                    return;
                }
                if (member.IsDependencyProperty())
                {
                    auto dp = identifier(member, target);
                    if (auto element = target.try_as<Element>())
                    {
                        get_self<Framework>(element)->SetThemeResourceBinding(dp, key);
                        return;
                    }
                    for (auto it = stack.rbegin(); it != stack.rend(); ++it)
                        if (auto element = it->try_as<Element>())
                        {
                            auto scope = get_self<Framework>(element);
                            scope->resourceTargets.push_back({ make_weak(target.as<xaml::DependencyObject>()), &descriptor(dp), key });
                            scope->refresh_resources();
                            return;
                        }
                }
                assign(target, member, resource(key));
            }

            void template_binding(Object const& target, Member const& member, Node const& node, hstring const& name)
            {
                if (!parent && (!validate || templateType.empty())) throw hresult_invalid_argument(name);
                auto source = parent ? find_property(parent, name) : nullptr;
                if (!source) source = identifier(property_path(*node.scope, name, templateType));
                if (!parent) return; // Initial validation has no control instance.
                auto control = get_self<xaml::Controls::implementation::Control>(parent);
                if (member.IsDependencyProperty())
                    control->template_binding(target.as<Element>(), identifier(member, target), source);
                else
                {
                    auto apply = [weak = make_weak(target), member](xaml::DependencyObject const& owner, Identifier const& key)
                    {
                        if (auto child = weak.get()) member.SetValue(child, owner.GetValue(key));
                    };
                    apply(parent, source);
                    control->templateTokens.emplace_back(source, parent.RegisterPropertyChangedCallback(source, apply));
                }
            }

            void write_text(Object const& target, Member const& member, Node const& node, hstring const& text)
            {
                auto type = member.Type();
                if (auto setter = target.try_as<xaml::Setter>(); setter && setter.Property() && member.Name() == L"Value")
                    type = target_member(setter.Property()).Type();
                assign(target, member, convert(type, text, *node.scope));
            }

            void attribute(Object const& target, Member const& member, Node const& node, Attribute const& a)
            {
                position = a.position;
                if (!is_extension(a.value))
                {
                    auto text = Text(a.value);
                    if (text.starts_with(L"{}")) text.remove_prefix(2);
                    write_text(target, member, node, hstring(text));
                    return;
                }
                auto expr = extension(node, a);
                auto name = local(expr.name);
                if (node.scope->directive(expr.name, L"Null"))
                {
                    if (!expr.attributes.empty()) throw hresult_invalid_argument(expr.name);
                    assign(target, member, nullptr);
                    return;
                }
                if (Text(expr.name).find(L':') == Text::npos && (name == L"StaticResource" || name == L"ThemeResource" ||
                    name == L"CustomResource" || name == L"TemplateBinding"))
                {
                    if (expr.attributes.size() != 1) throw hresult_invalid_argument(expr.name);
                    auto const& arg = expr.attributes.front();
                    Text expected = name == L"TemplateBinding" ? L"Property" : name == L"CustomResource" ? L"ResourceId" : L"ResourceKey";
                    if (!arg.name.empty() && arg.name != expected) throw hresult_invalid_argument(arg.name);
                    if (name == L"TemplateBinding") template_binding(target, member, node, arg.value);
                    else if (name == L"ThemeResource") theme(target, member, arg.value);
                    else if (name == L"StaticResource") assign(target, member, resource(arg.value));
                    else
                    {
                        auto setter = target.try_as<xaml::Setter>();
                        auto value = setter && setter.Property() && member.Name() == L"Value" ?
                            custom_resource(arg.value, nullptr, target_member(setter.Property())) : custom_resource(arg.value, target, member);
                        assign(target, member, value);
                    }
                    return;
                }
                auto info = type(expr, true);
                if (!info.IsMarkupExtension() && info.FullName() != name_of<xaml::Data::Binding>() &&
                    info.FullName() != name_of<xaml::Data::RelativeSource>())
                    throw hresult_invalid_argument(L"Invalid markup extension '" + expr.name + L"'");
                auto value = construct(expr, info);
                if (info.IsMarkupExtension())
                    value = provide_value(value, target, member, stack.front(), base, provider, node.scope->prefixes);
                assign(target, member, value);
            }

            void attributes(Object const& target, Type const& info, Node const& node, std::set<hstring>& written)
            {
                // Setter.Value is converted against the selected DP regardless of XML attribute order.
                Attribute const* deferred{};
                for (auto const& a : node.attributes)
                {
                    position = a.position;
                    auto const& scope = *node.scope;
                    auto name = a.name;
                    if (scope.directive(name, L"Key") || scope.directive(name, L"FieldModifier")) continue;
                    if (name == L"Name" || scope.directive(name, L"Name"))
                    {
                        if (!written.insert(L"Name").second) throw hresult_invalid_argument(name);
                        register_name(target, a.value);
                        continue;
                    }
                    if (name == L"xml:lang") name = L"Language";
                    else if (Text(name).find(L':') != Text::npos && scope.uri(name) == language)
                        throw hresult_invalid_argument(L"Invalid directive '" + name + L"'");
                    if (name.empty())
                    {
                        if (info.FullName() == name_of<xaml::Data::Binding>()) name = L"Path";
                        else if (info.FullName() == name_of<xaml::Data::RelativeSource>()) name = L"Mode";
                        else if (auto content = info.ContentProperty()) name = content.Name();
                        else throw hresult_invalid_argument(node.name);
                    }
                    auto field = member(info, scope, name);
                    if (!written.insert(field.IsAttachable() ? name : field.Name()).second) throw hresult_invalid_argument(name);
                    if (target.try_as<xaml::Setter>() && field.Name() == L"Value") deferred = &a;
                    else attribute(target, field, node, a);
                }
                if (deferred) attribute(target, info.GetMember(L"Value"), node, *deferred);
            }

            Object read(Node const& node, Object const& target = nullptr, Member const& field = nullptr)
            {
                position = node.position;
                if (node.is_text()) return box_value(node.text);
                if (node.scope->directive(node.name, L"Null"))
                {
                    if (!node.children.empty()) throw hresult_invalid_argument(node.name);
                    return nullptr;
                }
                if ((node.name == L"StaticResource" || node.name == L"ThemeResource") && node.scope->uri(node.name) == presentation)
                {
                    for (auto const& a : node.attributes)
                        if (a.name == L"ResourceKey") return resource(a.value);
                    throw hresult_invalid_argument(node.name);
                }
                auto full = full_name(*node.scope, node.name);
                auto info = lookup(full);
                if (!info || !info.IsConstructible())
                {
                    if (node.children.size() > 1 || (!node.children.empty() && !node.children.front()->is_text()))
                        throw hresult_invalid_argument(node.name);
                    for (auto const& a : node.attributes)
                        if (!node.scope->directive(a.name, L"Key")) throw hresult_invalid_argument(a.name);
                    auto value = node.children.empty() ? hstring{} : node.children.front()->text;
                    if (value.empty())
                    {
                        if (full == L"Windows.Foundation.Point") return box_value(winrt::Windows::Foundation::Point{});
                        if (full == L"Windows.Foundation.Rect") return box_value(winrt::Windows::Foundation::Rect{});
                        if (full == L"Windows.Foundation.Size") return box_value(winrt::Windows::Foundation::Size{});
                    }
                    return info ? convert(info, value, *node.scope) : literal(type_name(full), value);
                }
                auto result = construct(node, info);
                if (info.IsMarkupExtension() && field)
                    return provide_value(result, target, field, stack.front(), base, provider, node.scope->prefixes);
                return result;
            }

            void add(Object const& list, Type const& info, Node const& child, Object const& owner, Member const& field)
            {
                position = child.position;
                if (!list) throw hresult_invalid_argument(child.name);
                if (child.directive(L"Load") || child.directive(L"DeferLoadStrategy"))
                {
                    defer_element(list.as<xaml::Controls::UIElementCollection>(), child);
                    return;
                }
                Object value{ nullptr };
                if (child.is_text() && info && info.ItemType())
                {
                    auto item = info.ItemType();
                    if (item.FullName() == name_of<xaml::Documents::Inline>())
                    {
                        xaml::Documents::Run run;
                        run.Text(child.text);
                        value = run;
                    }
                    else value = convert(item, child.text, *child.scope);
                }
                else value = read(child, owner, field);

                auto map = list.try_as<Map>();
                if (map || (info && info.IsDictionary()))
                {
                    Object key{ nullptr };
                    if (auto explicitKey = child.directive(L"Key")) key = box_value(explicitKey->value);
                    else if (auto name = child.directive(L"Name")) key = box_value(name->value);
                    else if (auto element = value.try_as<Element>(); element && !element.Name().empty()) key = box_value(element.Name());
                    else if (auto style = value.try_as<xaml::Style>(); style && !style.TargetType().Name.empty())
                        key = box_value(style.TargetType());
                    if (!key || (map && map.HasKey(key))) throw hresult_invalid_argument(L"Missing or duplicate resource key");
                    if (info && info.IsDictionary()) info.AddToMap(list, key, value);
                    else map.Insert(key, value);
                }
                else
                {
                    if (child.directive(L"Key")) throw hresult_invalid_argument(L"Unexpected resource key");
                    if (info && info.IsCollection()) info.AddToVector(list, value);
                    else if (!populate(list, value)) throw hresult_invalid_argument(child.name);
                }
            }

            void defer_element(xaml::Controls::UIElementCollection const& list, Node const& child)
            {
                auto name = child.directive(L"Name");
                auto load = child.directive(L"Load");
                auto strategy = child.directive(L"DeferLoadStrategy");
                if (!name || name->value.empty() || (strategy && (load || strategy->value != L"Lazy")) ||
                    !names.insert(name->value).second) throw hresult_invalid_argument(child.name);
                auto initial = load && unbox_value<bool>(literal(type_name(L"Boolean"), load->value));
                auto body = std::make_shared<Node>(child);
                std::erase_if(body->attributes, [&](auto const& a)
                {
                    return child.scope->directive(a.name, L"Load") || child.scope->directive(a.name, L"DeferLoadStrategy");
                });
                auto root = get_self<Framework>(stack.front().as<Element>());
                auto realize = [body, items = make_weak(list), index = list.Size(), metadata = make_weak(provider),
                    resources = dictionaries(), owner = make_weak(parent), type = templateType, uri = base,
                    realized = std::make_shared<weak_ref<xaml::UIElement>>()]() -> Object
                {
                    if (auto value = realized->get()) return value;
                    auto children = items.get();
                    if (!children) return nullptr;
                    auto where = body->position;
                    Builder builder{ metadata.get(), where, false };
                    builder.parent = owner.get();
                    builder.outer = resources;
                    builder.templateType = type;
                    builder.base = uri;
                    auto value = builder.read(*body).as<xaml::UIElement>();
                    auto impl = get_self<Framework>(value.as<Element>());
                    impl->scopeRoot = false;
                    impl->defer = [items, realized]
                    {
                        auto list = items.get();
                        auto value = realized->get();
                        uint32_t index{};
                        if (!list || !value || !list.IndexOf(value, index)) throw hresult_invalid_argument();
                        *realized = {};
                        try { list.RemoveAt(index); }
                        catch (...) { *realized = value; throw; }
                    };
                    *realized = value;
                    try { children.InsertAt(std::min(index, children.Size()), value); }
                    catch (...) { *realized = {}; throw; }
                    return value;
                };
                if (initial) realize();
                root->namedObjects.emplace(name->value, std::move(realize));
            }

            void content(Object const& target, Member const& field, Node const& child, std::set<hstring>& written)
            {
                auto type = field.Type();
                if (!type) throw hresult_invalid_argument(field.Name());
                auto key = field.IsAttachable() ? field.TargetType().FullName() + L"." + field.Name() : field.Name();
                bool collection = type.IsCollection() || type.IsDictionary() || Text(type.FullName()).starts_with(L"Windows.Foundation.Collections.IMap");
                if (collection && !field.IsReadOnly() && !child.is_text() && !child.directive(L"Key") &&
                    full_name(*child.scope, child.name) == type.FullName()) collection = false;
                if (collection)
                {
                    auto list = field.GetValue(target);
                    if (!list && !field.IsReadOnly() && type.IsConstructible())
                    {
                        list = type.ActivateInstance();
                        field.SetValue(target, list);
                    }
                    if (auto dict = list.try_as<Dictionary>()) stack.push_back(dict);
                    add(list, type, child, target, field);
                    if (list.try_as<Dictionary>()) stack.pop_back();
                }
                else
                {
                    if (!written.insert(key).second) throw hresult_invalid_argument(L"Duplicate property '" + key + L"'");
                    if (child.is_text()) write_text(target, field, child, child.text);
                    else assign(target, field, read(child, target, field));
                }
            }

            void defer_template(Object const& target, std::shared_ptr<Node> const& child)
            {
                auto control = target.try_as<xaml::Controls::ControlTemplate>();
                auto owner = control ? control.TargetType().Name : hstring{};
                if (control && owner.empty()) owner = hstring(name_of<Control>());
                auto create = [child, resources = dictionaries(), metadata = make_weak(provider), owner, uri = base]
                    (Control const& parent, bool initial)
                {
                    auto where = child->position;
                    Builder builder{ metadata.get(), where, initial };
                    builder.outer = resources;
                    builder.parent = parent;
                    builder.templateType = owner;
                    builder.base = uri;
                    auto result = builder.read(*child).as<xaml::UIElement>();
                    if (!result) throw hresult_invalid_argument(child->name);
                    return result;
                };
                auto panel = target.try_as<xaml::Controls::ItemsPanelTemplate>();
                if (validate)
                {
                    auto instance = create(nullptr, true);
                    if (panel) (void)instance.as<xaml::Controls::Panel>();
                }
                if (control)
                    get_self<xaml::Controls::implementation::ControlTemplate>(control)->build =
                        [create](Control const& parent) { return create(parent, false); };
                else if (auto data = target.try_as<xaml::DataTemplate>())
                    get_self<xaml::implementation::DataTemplate>(data)->build = [create] { return create(nullptr, false); };
                else if (panel)
                    get_self<xaml::Controls::implementation::ItemsPanelTemplate>(panel)->build =
                        [create] { return create(nullptr, false).as<xaml::Controls::Panel>(); };
                else throw hresult_invalid_argument(child->name);
            }

            Object construct(Node const& node, Type const& info)
            {
                position = node.position;
                info.RunInitializer();
                auto result = info.ActivateInstance();
                if (!result) throw hresult_invalid_argument(node.name);
                if (auto element = result.try_as<Element>())
                {
                    auto impl = get_self<Framework>(element);
                    impl->baseUri = base;
                    impl->scopeRoot = stack.empty();
                }
                stack.push_back(result);
                std::set<hstring> written;
                attributes(result, info, node, written);
                std::set<hstring> explicitMembers;
                for (auto const& child : node.children)
                {
                    position = child->position;
                    if (child->is_property())
                    {
                        if (!child->attributes.empty() || !explicitMembers.insert(child->name).second)
                            throw hresult_invalid_argument(child->name);
                        // VisualStateGroups is a get-only attached collection without a public DP identifier.
                        if (local(child->name) == L"VisualStateManager.VisualStateGroups" &&
                            child->scope->uri(child->name) == presentation)
                        {
                            auto groups = xaml::VisualStateManager::GetVisualStateGroups(result.as<Element>());
                            for (auto const& item : child->children) groups.Append(read(*item).as<xaml::VisualStateGroup>());
                            continue;
                        }
                        auto field = member(info, *child->scope, child->name);
                        for (auto const& item : child->children) content(result, field, *item, written);
                    }
                    else if (result.try_as<xaml::FrameworkTemplate>())
                    {
                        if (node.children.size() != 1 || child->is_text()) throw hresult_invalid_argument(node.name);
                        defer_template(result, child);
                    }
                    else if (info.IsCollection() || info.IsDictionary()) add(result, info, *child, result, nullptr);
                    else if (auto field = info.ContentProperty()) content(result, field, *child, written);
                    else throw hresult_invalid_argument(L"No content property on '" + node.name + L"'");
                }
                stack.pop_back();
                return result;
            }
        };
    }

    Object load(hstring const& input, bool validate)
    {
        Position where{};
        try
        {
            if (input.size() > UINT32_MAX / sizeof(wchar_t)) throw hresult_invalid_argument();
            auto bytes = std::span(reinterpret_cast<uint8_t const*>(input.c_str()), size_t(input.size()) * sizeof(wchar_t));
            auto document = parse(bytes, true, where);
            auto provider = xaml::implementation::Application::Current().try_as<Provider>();
            Builder builder{ provider, where, validate };
            return builder.read(*document);
        }
        catch (hresult_error const& error)
        {
            if (error.code() == E_OUTOFMEMORY) throw;
            throw hresult_error(static_cast<HRESULT>(0x802B000A), error.message() + L" [Line: " + to_hstring(where.line) +
                L" Position: " + to_hstring(where.column) + L"]");
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    mux::runtime::Object XamlReader::Load(hstring const& xaml)
    {
        return mux::runtime::markup::syntax::load(xaml, false);
    }

    mux::runtime::Object XamlReader::LoadWithInitialTemplateValidation(hstring const& xaml)
    {
        return mux::runtime::markup::syntax::load(xaml, true);
    }
}
