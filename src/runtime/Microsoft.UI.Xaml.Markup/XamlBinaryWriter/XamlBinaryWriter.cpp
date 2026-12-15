// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "XamlBinaryWriter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Markup/XamlReader/Syntax.h"
#include <deque>

namespace mux::runtime::markup::syntax
{
    using namespace winrt;

    namespace
    {
        namespace index
        {
#include "WinUI.states.g.inl"
        }

        enum class Op : uint8_t
        {
            PopScope = 2, AddNamespace = 3, SetValue = 7, Append = 8, AddWithKey = 10, CheckPeerType = 11,
            SetName = 13, GetResourcePropertyBag = 14, CustomRuntimeData = 15, DeferredProperty = 17, PushNamespace = 18,
            GetValue = 19, PushType = 20, PushConstant = 21, PushConverted = 22, CreateType = 23,
            SetConstant = 26, SetConverted = 27, SetProperty = 28,
            SetType = 29, StaticResource = 30, MarkupExtension = 32, End = 33, ThemeResource = 36,
            EndProvideValue = 40
        };

        enum class Value : uint8_t
        {
            False = 1, True = 2, Float = 3, Int32 = 4, SharedString = 5, Thickness = 6, GridLength = 7,
            Color = 8, UniqueString = 9, Enum = 11
        };

        uint32_t length(size_t size)
        {
            if (size > UINT32_MAX) throw hresult_invalid_argument();
            return static_cast<uint32_t>(size);
        }

        uint16_t token(uint32_t id, bool stable = false)
        {
            if (id >= 0x8000) throw hresult_invalid_argument();
            return uint16_t(id | (stable ? 0x8000 : 0));
        }

        struct Bytes
        {
            std::vector<uint8_t> data;

            void append(void const* input, size_t size)
            {
                if (!size) return;
                if (size > UINT32_MAX - data.size()) throw hresult_invalid_argument();
                auto first = static_cast<uint8_t const*>(input);
                data.insert(data.end(), first, first + size);
            }

            template<class T> void put(T value)
            {
                static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>);
                append(&value, sizeof(value));
            }

            void text(hstring const& value)
            {
                put(value.size());
                append(value.c_str(), size_t(value.size()) * sizeof(wchar_t));
            }

            void number(uint32_t value)
            {
                while (value >= 128)
                {
                    put(uint8_t(value | 0x80));
                    value >>= 7;
                }
                put(uint8_t(value));
            }

            void node(Op op, uint16_t id) { put(op); put(id); }
            void append(Bytes const& other) { append(other.data.data(), other.data.size()); }
        };

        template<class Key> struct Table
        {
            std::map<Key, uint32_t> rows;
            Bytes body;

            template<class F> uint32_t intern(Key const& key, F emit)
            {
                auto [it, inserted] = rows.emplace(key, length(rows.size()));
                if (inserted) emit(body);
                return it->second;
            }

            void write(Bytes& result) const
            {
                result.put(length(rows.size()));
                result.append(body);
            }
        };

        struct Program : Bytes
        {
            std::set<uint16_t> statics, themes;
        };

        struct Encoder : Schema
        {
            Position& position;
            Table<hstring> strings, assemblies, namespaces, types, uris;
            Table<std::pair<hstring, hstring>> members;
            std::deque<Program> programs;
            hstring styleTarget;
            Member setterTarget{ nullptr };

            Encoder(Provider const& metadata, Position& where) : Schema{ metadata }, position(where) {}

            uint32_t string_id(hstring const& value)
            {
                return strings.intern(value, [&](Bytes& b) { b.text(value); b.put(uint16_t{}); });
            }

            uint16_t xml_id(hstring const& uri)
            {
                return token(uris.intern(uri, [&](Bytes& b) { b.put(string_id(uri)); }));
            }

            uint32_t local_type(hstring const& full)
            {
                return types.intern(full, [&](Bytes& b)
                {
                    auto name = Text(full);
                    auto split = name.rfind(L'.');
                    auto ns = split == Text::npos ? hstring{} : hstring(name.substr(0, split));
                    auto id = namespaces.intern(ns, [&](Bytes& entry)
                    {
                        auto assembly = assemblies.intern(L"System.Windows", [&](Bytes& row)
                        {
                            row.put(uint32_t{ 1 }); // Native XAML type information provider.
                            row.put(string_id(L"System.Windows"));
                        });
                        entry.put(assembly);
                        entry.put(string_id(ns));
                    });
                    b.put(uint32_t{});
                    b.put(id);
                    b.put(string_id(hstring(name.substr(split == Text::npos ? 0 : split + 1))));
                });
            }

            uint16_t type_id(hstring const& full)
            {
                if (auto id = stable_type(full)) return token(id, true);
                if (full == L"String") return token(index::String, true);
                if (full == L"Boolean") return token(index::Boolean, true);
                if (full == L"Double") return token(index::Double, true);
                if (full == L"Int32") return token(index::Int32, true);
                if (full == L"Windows.UI.Color") return token(index::Color, true);
                if (full == L"Windows.Foundation.Point") return token(index::Point, true);
                if (full == L"Windows.Foundation.Uri") return token(index::Uri, true);
                return token(local_type(full));
            }

            uint16_t member_id(Member const& field, Type const& context)
            {
                if (auto key = descriptor_for(field); key && key->xbfProperty) return token(key->xbfProperty, true);
                auto target = field.TargetType();
                auto owner = target ? target.FullName() : context.FullName();
                auto name = field.Name();
                if (name == L"TargetType")
                {
                    if (owner == name_of<xaml::Style>()) return token(index::Style_TargetType, true);
                    if (owner == name_of<xaml::Controls::ControlTemplate>()) return token(index::ControlTemplate_TargetType, true);
                }
                if (owner == name_of<xaml::Data::Binding>())
                {
                    if (name == L"Source") return token(index::Binding_Source, true);
                    if (name == L"Path") return token(index::Binding_Path, true);
                }
                return token(members.intern({ owner, name }, [&](Bytes& b)
                {
                    b.put(uint32_t{});
                    b.put(local_type(owner));
                    b.put(string_id(name));
                }));
            }

            void string_value(Bytes& b, hstring const& text)
            {
                if (text.size() <= 64 && strings.rows.size() < 0x8000)
                {
                    b.put(Value::SharedString);
                    b.put(token(string_id(text)));
                }
                else
                {
                    b.put(Value::UniqueString);
                    b.text(text);
                }
            }

            void constant(Bytes& b, hstring const& typeName, hstring const& text)
            {
                auto name = Text(typeName);
                if (name == L"String" || name == L"Object") return string_value(b, text);
                if (name == L"Boolean")
                {
                    b.put(unbox_value<bool>(literal(type_name(typeName), text)) ? Value::True : Value::False);
                    return;
                }
                if (name == L"Int32")
                {
                    b.put(Value::Int32);
                    b.put(unbox_value<int32_t>(literal(type_name(typeName), text)));
                    return;
                }
                if (name == L"Double" || name == L"Single")
                {
                    b.put(Value::Float);
                    b.put(static_cast<float>(unbox_value<double>(literal(type_name(L"Double"), text))));
                    return;
                }
                if (name == name_of<xaml::Thickness>())
                {
                    auto value = unbox_value<xaml::Thickness>(literal(type_name(typeName), text));
                    b.put(Value::Thickness);
                    for (auto part : { value.Left, value.Top, value.Right, value.Bottom }) b.put(static_cast<float>(part));
                    return;
                }
                if (name == name_of<xaml::GridLength>())
                {
                    auto value = unbox_value<xaml::GridLength>(literal(type_name(typeName), text));
                    b.put(Value::GridLength);
                    b.put(uint32_t(value.GridUnitType));
                    b.put(static_cast<float>(value.Value));
                    return;
                }
                using Color = winrt::Windows::UI::Color;
                if (name == name_of<Color>() || name == name_of<xaml::Media::Brush>())
                {
                    auto color = unbox_value<Color>(literal(type_name(L"Windows.UI.Color"), text));
                    b.put(Value::Color);
                    b.put(uint32_t(color.A) << 24 | uint32_t(color.R) << 16 | uint32_t(color.G) << 8 | color.B);
                    return;
                }
                // Only stable enums are persisted numerically. Unknown or app-defined
                // value types keep their source text for the runtime type converter.
                if (auto id = stable_type(name))
                {
                    auto info = resolve(name);
                    if (info && !info.IsBindable())
                    {
                        auto value = literal(type_name(typeName), text);
                        b.put(Value::Enum);
                        b.put(id);
                        b.put(value.as<winrt::Windows::Foundation::IPropertyValue>().GetUInt32());
                        return;
                    }
                }
                string_value(b, text);
            }

            void set_value(Program& out, Type const& context, Member const& field, Node const& owner,
                Attribute const& attribute, bool markup = true)
            {
                position = attribute.position;
                auto id = member_id(field, context);
                auto text = attribute.value;
                if (field.IsReadOnly()) throw hresult_invalid_argument(field.Name());
                if (markup && is_extension(text))
                {
                    auto expr = extension(owner, attribute);
                    auto name = Text(expr.name);
                    if (expr.scope->directive(name, L"Null"))
                    {
                        if (!expr.attributes.empty()) throw hresult_invalid_argument(expr.name);
                        out.node(Op::PushType, token(index::NullExtension, true));
                        out.put(Op::End);
                        out.node(Op::MarkupExtension, id);
                        return;
                    }
                    if (name == L"StaticResource" || name == L"ThemeResource" ||
                        name == L"TemplateBinding" || name == L"CustomResource")
                    {
                        if (expr.attributes.size() != 1) throw hresult_invalid_argument(expr.name);
                        auto const& arg = expr.attributes.front();
                        auto const& key = arg.value;
                        if (name == L"TemplateBinding" || name == L"CustomResource")
                        {
                            bool custom = name == L"CustomResource";
                            if (!arg.name.empty() && arg.name != (custom ? L"ResourceId" : L"Property"))
                                throw hresult_invalid_argument(arg.name);
                            out.node(Op::PushType, token(custom ? index::CustomResource : index::TemplateBinding, true));
                            out.node(Op::SetConverted, token(custom ? index::CustomResource_ResourceKey : index::TemplateBinding_Property, true));
                            string_value(out, key);
                            out.put(Op::End);
                            out.node(Op::MarkupExtension, id);
                        }
                        else
                        {
                            if (!arg.name.empty() && arg.name != L"ResourceKey") throw hresult_invalid_argument(arg.name);
                            bool theme = name == L"ThemeResource";
                            (theme ? out.themes : out.statics).insert(token(string_id(key)));
                            out.node(theme ? Op::ThemeResource : Op::StaticResource, id);
                            string_value(out, key);
                        }
                        return;
                    }
                    auto info = type(expr, true);
                    if (!info.IsMarkupExtension() && info.FullName() != name_of<xaml::Data::Binding>() &&
                        info.FullName() != name_of<xaml::Data::RelativeSource>()) throw hresult_invalid_argument(expr.name);
                    object(out, expr, info, owner.scope.get());
                    out.node(Op::MarkupExtension, id);
                    return;
                }
                if (markup && Text(text).starts_with(L"{}")) text = hstring(Text(text).substr(2));
                auto destination = field.Type().FullName();
                if (destination == name_of<TypeName>())
                {
                    auto full = full_name(*owner.scope, trim(text));
                    if (context.FullName() == name_of<xaml::Style>()) styleTarget = full;
                    out.node(Op::SetType, id);
                    out.put(type_id(full));
                }
                else if (destination == name_of<Identifier>())
                {
                    auto value = trim(text);
                    if (value.starts_with(L'(') && value.ends_with(L')')) value = value.substr(1, value.size() - 2);
                    auto dot = value.find(L'.');
                    auto target = lookup(dot == Text::npos ? styleTarget : full_name(*owner.scope, value.substr(0, dot)));
                    if (!target) throw hresult_invalid_argument(text);
                    auto property = member(target, *owner.scope, value);
                    if (!property.IsDependencyProperty()) throw hresult_invalid_argument(text);
                    if (context.FullName() == name_of<xaml::Setter>()) setterTarget = property;
                    out.node(Op::SetProperty, id);
                    out.put(member_id(property, target));
                }
                else
                {
                    if (setterTarget && context.FullName() == name_of<xaml::Setter>() && field.Name() == L"Value")
                        destination = setterTarget.Type().FullName();
                    if (destination == name_of<xaml::CornerRadius>() || destination == name_of<winrt::Windows::Foundation::Uri>())
                    {
                        out.node(Op::PushConverted, type_id(destination));
                        string_value(out, text);
                        out.put(Op::End);
                        out.node(Op::SetValue, id);
                    }
                    else
                    {
                        out.node(destination == L"String" || destination == L"Object" ? Op::SetConstant : Op::SetConverted, id);
                        constant(out, destination, text);
                    }
                }
            }

            void attributes(Program& out, Type const& info, Node const& node, std::set<hstring>& written)
            {
                if (auto uid = node.directive(L"Uid"))
                {
                    position = uid->position;
                    if (uid->value.empty()) throw hresult_invalid_argument(uid->name);
                    out.put(Op::GetResourcePropertyBag);
                    string_value(out, uid->value);
                }
                Attribute const* deferred{};
                for (auto const& a : node.attributes)
                {
                    position = a.position;
                    auto const& scope = *node.scope;
                    auto name = a.name;
                    if (scope.directive(name, L"Key") || scope.directive(name, L"FieldModifier") || scope.directive(name, L"Uid")) continue;
                    if (scope.directive(name, L"Class"))
                    {
                        out.put(Op::CheckPeerType);
                        out.text(a.value);
                        continue;
                    }
                    if (scope.directive(name, L"Name") || name == L"Name")
                    {
                        if (a.value.empty() || !written.insert(L"Name").second) throw hresult_invalid_argument(name);
                        out.put(Op::SetName);
                        string_value(out, a.value);
                        continue;
                    }
                    auto field = attribute_member(info, node, a);
                    if (!written.insert(member_key(field)).second) throw hresult_invalid_argument(name);
                    if (info.FullName() == name_of<xaml::Setter>() && field.Name() == L"Value") deferred = &a;
                    else set_value(out, info, field, node, a);
                }
                if (deferred) set_value(out, info, info.GetMember(L"Value"), node, *deferred);
            }

            void emit(Program& out, Node const& node, Scope const* inherited)
            {
                position = node.position;
                if (node.scope->directive(node.name, L"Null"))
                {
                    auto keyed = node.directive(L"Key") != nullptr;
                    if (!node.children.empty() || node.attributes.size() != size_t(keyed)) throw hresult_invalid_argument(node.name);
                    out.node(Op::PushType, token(index::NullExtension, true));
                    out.put(keyed ? Op::EndProvideValue : Op::End);
                    return;
                }
                auto full = full_name(*node.scope, node.name);
                auto info = lookup(full);
                if (info && info.IsConstructible()) return object(out, node, info, inherited);
                if (node.children.size() > 1 || (!node.children.empty() && !node.children.front()->is_text()))
                    throw hresult_invalid_argument(node.name);
                for (auto const& a : node.attributes)
                    if (!node.scope->directive(a.name, L"Key")) throw hresult_invalid_argument(a.name);
                if (!info && Text(full).find(L'.') != Text::npos && !stable_type(full) && !Text(full).starts_with(L"Windows."))
                    throw hresult_invalid_argument(node.name);
                auto value = node.children.empty() ? hstring{} : node.children.front()->text;
                out.node(full == L"String" ? Op::PushConstant : Op::PushConverted, type_id(full));
                constant(out, full, value);
                out.put(Op::End);
            }

            void add(Program& out, Node const& node, Type const& collection, Scope const& inherited)
            {
                if (node.directive(L"Load") || node.directive(L"DeferLoadStrategy"))
                {
                    if (collection.FullName() != name_of<xaml::Controls::UIElementCollection>())
                        throw hresult_invalid_argument(node.name);
                    hstring name;
                    bool initial{};
                    auto body = node.deferred_body(name, initial);
                    out.node(Op::PushType, token(index::DeferredElement, true));
                    out.put(Op::CustomRuntimeData);
                    substream(out, *body);
                    out.number(9); // DeferredElement_v3
                    out.put(token(string_id(name)));
                    out.number(0); // No non-deferred properties.
                    out.put(initial ? Value::True : Value::False);
                    out.put(Op::End);
                    out.put(Op::Append);
                    return;
                }
                if (collection.IsDictionary() && !node.is_text() && !node.directive(L"Key") && !node.directive(L"Name") &&
                    full_name(*node.scope, node.name) == name_of<xaml::Style>())
                {
                    for (auto const& a : node.attributes)
                    {
                        if (a.name != L"TargetType") continue;
                        auto key = full_name(*node.scope, trim(a.value));
                        // ResourceDictionary_v3 keeps type keys separate from string keys.
                        out.put(Op::CustomRuntimeData);
                        substream(out, node);
                        out.number(10);
                        out.number(0); // Explicit resources.
                        out.number(0); // Eager resources.
                        out.number(1);
                        out.put(token(string_id(key)));
                        out.number(0); // Offset of the implicit style.
                        out.number(0); // Conditional explicit resources.
                        out.number(0); // Conditional implicit resources.
                        out.number(0); // Conditional scope predicates.
                        return;
                    }
                }
                if (node.is_text())
                {
                    auto item = collection.ItemType();
                    if (!item) throw hresult_invalid_argument();
                    auto name = item.FullName();
                    if (name == L"Microsoft.UI.Xaml.Documents.Inline")
                    {
                        auto run = lookup(L"Microsoft.UI.Xaml.Documents.Run");
                        if (!run) throw hresult_invalid_argument(name);
                        out.node(Op::PushType, type_id(run.FullName()));
                        set_value(out, run, run.ContentProperty(), node, { node.position, {}, node.text }, false);
                    }
                    else
                    {
                        if (name == L"Object") name = L"String";
                        out.node(name == L"String" ? Op::PushConstant : Op::PushConverted, type_id(name));
                        constant(out, name, node.text);
                    }
                    out.put(Op::End);
                }
                else emit(out, node, &inherited);

                if (collection.IsDictionary() || Text(collection.FullName()).starts_with(L"Windows.Foundation.Collections.IMap"))
                {
                    auto key = node.directive(L"Key");
                    if (!key) key = node.directive(L"Name");
                    if (!key)
                        for (auto const& a : node.attributes)
                            if (a.name == L"Name") key = &a;
                    if (!key) throw hresult_invalid_argument(L"Missing dictionary key");
                    out.put(Op::AddWithKey);
                    string_value(out, key->value);
                }
                else
                {
                    if (node.directive(L"Key")) throw hresult_invalid_argument(node.name);
                    out.put(Op::Append);
                }
            }

            void content(Program& out, Type const& owner, Member const& field, Node const& parent,
                Node const& child, std::set<hstring>& written)
            {
                position = child.position;
                auto id = member_id(field, owner);
                auto target = field.Type();
                auto key = member_key(field);
                if (populate_member(field, child))
                {
                    out.node(Op::GetValue, id);
                    add(out, child, target, *parent.scope);
                    out.put(Op::PopScope);
                    return;
                }
                if (field.IsReadOnly() || !written.insert(key).second) throw hresult_invalid_argument(key);
                if (child.is_text()) set_value(out, owner, field, child, { child.position, field.Name(), child.text }, false);
                else
                {
                    emit(out, child, parent.scope.get());
                    bool extension = child.scope->directive(child.name, L"Null");
                    if (!extension)
                        if (auto info = lookup(full_name(*child.scope, child.name)))
                            extension = info.IsMarkupExtension() || info.FullName() == name_of<xaml::Data::Binding>();
                    out.node(extension ? Op::MarkupExtension : Op::SetValue, id);
                }
            }

            void substream(Program& out, Node const& child)
            {
                auto next = length(programs.size());
                auto& body = programs.emplace_back();
                emit(body, child, nullptr);
                out.number(next);
                out.number(length(body.statics.size()));
                out.number(length(body.themes.size()));
                for (auto id : body.statics) out.put(id);
                for (auto id : body.themes) out.put(id);
            }

            void object(Program& out, Node const& node, Type const& info, Scope const* inherited)
            {
                bool pushed{};
                if (node.scope.get() != inherited)
                    for (auto const& [prefix, uri] : node.scope->prefixes)
                    {
                        if (inherited)
                        {
                            auto it = inherited->prefixes.find(prefix);
                            if (it != inherited->prefixes.end() && it->second == uri) continue;
                        }
                        out.node(pushed ? Op::AddNamespace : Op::PushNamespace, xml_id(uri));
                        out.text(prefix);
                        pushed = true;
                    }
                out.node(pushed ? Op::CreateType : Op::PushType, type_id(info.FullName()));
                auto previousStyle = styleTarget;
                auto previousSetter = std::exchange(setterTarget, nullptr);
                std::set<hstring> written, explicitMembers;
                attributes(out, info, node, written);
                for (auto const& child : node.children)
                {
                    position = child->position;
                    if (child->is_property())
                    {
                        if (!child->attributes.empty() || !explicitMembers.insert(child->name).second)
                            throw hresult_invalid_argument(child->name);
                        if (local(child->name) == L"VisualStateManager.VisualStateGroups" && child->scope->uri(child->name) == presentation)
                        {
                            out.node(Op::GetValue, token(index::VisualStateManager_VisualStateGroups, true));
                            for (auto const& item : child->children)
                            {
                                emit(out, *item, node.scope.get());
                                out.put(Op::Append);
                            }
                            out.put(Op::PopScope);
                            continue;
                        }
                        auto field = member(info, *child->scope, child->name);
                        for (auto const& item : child->children) content(out, info, field, node, *item, written);
                    }
                    else if (info.FullName() == name_of<xaml::DataTemplate>() || info.FullName() == name_of<xaml::Controls::ControlTemplate>() ||
                        info.FullName() == name_of<xaml::Controls::ItemsPanelTemplate>())
                    {
                        if (node.children.size() != 1 || child->is_text()) throw hresult_invalid_argument(node.name);
                        out.node(Op::DeferredProperty, token(index::FrameworkTemplate_Template, true));
                        substream(out, *child);
                    }
                    else if (info.IsCollection() || info.IsDictionary()) add(out, *child, info, *node.scope);
                    else if (auto field = info.ContentProperty()) content(out, info, field, node, *child, written);
                    else throw hresult_invalid_argument(node.name);
                }
                styleTarget = previousStyle;
                setterTarget = previousSetter;
                out.put(Op::End);
            }

            std::vector<uint8_t> encode(Node const& root)
            {
                emit(programs.emplace_back(), root, nullptr);
                Bytes metadata;
                metadata.put(uint32_t{ 2 });
                metadata.put(uint32_t{ 1 });
                // XBF 2.1 metadata offsets are relative to the version record.
                // The 64-byte source checksum is optional for stream input.
                auto offsets = metadata.data.size();
                metadata.data.resize(offsets + 6 * sizeof(uint64_t) + 64);
                auto table = [&](auto const& values)
                {
                    uint64_t position = metadata.data.size();
                    std::memcpy(metadata.data.data() + offsets, &position, sizeof(position));
                    offsets += sizeof(position);
                    values.write(metadata);
                };
                table(strings);
                table(assemblies);
                table(namespaces);
                table(types);
                table(members);
                table(uris);

                // A substream's second offset starts its optional line stream.
                // Offsets exclude the stream count and the entire offset table.
                Bytes body;
                body.put(length(programs.size()));
                size_t cursor{};
                for (auto const& program : programs)
                {
                    body.put(length(cursor));
                    cursor += program.data.size();
                    body.put(length(cursor));
                }
                for (auto const& program : programs) body.append(program);
                Bytes file;
                file.put(uint32_t{ 0x00464258 });
                file.put(length(metadata.data.size()));
                file.put(length(body.data.size()));
                file.append(metadata);
                file.append(body);
                return std::move(file.data);
            }
        };
    }

    std::vector<uint8_t> compile(std::span<uint8_t const> bytes, Provider const& metadata, Position& where)
    {
        auto document = parse(bytes, false, where);
        return Encoder{ metadata, where }.encode(*document);
    }
}

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    Markup::XamlBinaryWriterErrorInformation XamlBinaryWriter::Write(Streams const& inputStreams,
        Streams const& outputStreams, Markup::IXamlMetadataProvider const& xamlMetadataProvider)
    {
        using namespace winrt::Windows::Storage::Streams;
        using Operation = winrt::Windows::Foundation::IAsyncOperation<uint32_t>;
        if (!inputStreams || !outputStreams || !xamlMetadataProvider) throw hresult_invalid_argument();
        auto count = inputStreams.Size();
        if (count != outputStreams.Size()) throw hresult_invalid_argument();
        for (uint32_t i = 0; i < count; ++i)
        {
            auto source = inputStreams.GetAt(i);
            if (!source) throw hresult_invalid_argument();
            auto size = source.Size();
            if (size > UINT32_MAX) throw hresult_invalid_argument();
            auto input = source.GetInputStreamAt(0);
            if (!input) continue;

            // Write is synchronous. Stream failures propagate across the ABI,
            // while parser failures return the first bad input and its location.
            DataReader reader(input);
            auto loaded = reader.LoadAsync(static_cast<uint32_t>(size)).as<Operation>().get_unchecked();
            std::vector<uint8_t> bytes(loaded);
            reader.ReadBytes(bytes);
            reader.DetachStream();

            mux::runtime::markup::syntax::Position position;
            std::vector<uint8_t> binary;
            try
            {
                binary = mux::runtime::markup::syntax::compile(bytes, xamlMetadataProvider, position);
            }
            catch (hresult_error const& error)
            {
                if (error.code() == E_OUTOFMEMORY) throw;
                return { i, position.line, position.column };
            }

            auto destination = outputStreams.GetAt(i);
            if (!destination) throw hresult_invalid_argument();
            auto output = destination.GetOutputStreamAt(0);
            if (!output) continue;
            destination.Size(binary.size());
            DataWriter writer(output);
            writer.WriteBytes(binary);
            auto written = writer.StoreAsync().as<Operation>().get_unchecked();
            writer.DetachStream();
            if (written != binary.size()) throw hresult_error(E_UNEXPECTED);
        }
        return {};
    }
}
