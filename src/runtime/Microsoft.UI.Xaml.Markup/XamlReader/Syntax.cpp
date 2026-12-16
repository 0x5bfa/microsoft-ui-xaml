// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ResourceManagerRequestedEventArgs/ResourceManagerRequestedEventArgs.h"
#include "XamlReader.h"
#include "Syntax.h"
#include "runtime/Microsoft.UI.Xaml.Markup/XamlBindingHelper/XamlBindingHelper.h"
#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>
#include <winrt/Windows.Foundation.Metadata.h>
#include <xmllite.h>
#include <array>
#include <charconv>
#include <cmath>

#pragma comment(lib, "xmllite.lib")

namespace mux::runtime::markup::syntax
{
    using namespace winrt;

    Text trim(Text value)
    {
        auto start = value.find_first_not_of(space);
        return start == Text::npos ? Text{} : value.substr(start, value.find_last_not_of(space) + 1 - start);
    }

    Text local(Text name)
    {
        auto colon = name.find(L':');
        return colon == Text::npos ? name : name.substr(colon + 1);
    }

    Text Scope::uri(Text name) const
    {
        auto colon = name.find(L':');
        auto prefix = colon == Text::npos ? hstring{} : hstring(name.substr(0, colon));
        auto it = prefixes.find(prefix);
        if (it == prefixes.end() || it->second.empty()) throw hresult_invalid_argument(L"Missing XML namespace for '" + hstring(name) + L"'");
        return it->second;
    }

    bool Scope::directive(Text name, Text keyword) const
    {
        return name.find(L':') != Text::npos && local(name) == keyword && uri(name) == language;
    }

    Attribute const* Node::directive(Text keyword) const
    {
        for (auto const& attribute : attributes)
            if (scope->directive(attribute.name, keyword)) return &attribute;
        return nullptr;
    }

    std::shared_ptr<Node> Node::deferred_body(hstring& key, bool& initial) const
    {
        auto id = directive(L"Name");
        auto load = directive(L"Load");
        auto strategy = directive(L"DeferLoadStrategy");
        if (!id || id->value.empty() || (strategy && (load || strategy->value != L"Lazy")))
            throw hresult_invalid_argument(name);
        key = id->value;
        initial = load && unbox_value<bool>(literal(type_name(L"Boolean"), load->value));
        auto body = std::make_shared<Node>(*this);
        std::erase_if(body->attributes, [&](auto const& a)
        {
            return scope->directive(a.name, L"Load") || scope->directive(a.name, L"DeferLoadStrategy");
        });
        return body;
    }

    namespace
    {
        constexpr Text compatibility = L"http://schemas.openxmlformats.org/markup-compatibility/2006";

        // Conditional namespaces are evaluated before resolving types. Inactive
        // branches may refer to classes absent from the current contract.
        bool enabled(Text expression)
        {
            using Api = winrt::Windows::Foundation::Metadata::ApiInformation;
            auto open = expression.find(L'(');
            if (open == Text::npos || !expression.ends_with(L')')) throw hresult_invalid_argument(hstring(expression));
            auto test = expression.substr(0, open);
            auto arguments = expression.substr(open + 1, expression.size() - open - 2);
            auto comma = arguments.find(L',');
            auto name = hstring(trim(arguments.substr(0, comma)));
            auto argument = comma == Text::npos ? Text{} : trim(arguments.substr(comma + 1));
            if (test == L"IsTypePresent" || test == L"IsTypeNotPresent")
                return Api::IsTypePresent(name) == (test == L"IsTypePresent");
            if (test == L"IsPropertyPresent" || test == L"IsPropertyNotPresent")
                return Api::IsPropertyPresent(name, hstring(argument)) == (test == L"IsPropertyPresent");
            if (test == L"IsApiContractPresent" || test == L"IsApiContractNotPresent")
            {
                auto version = [](Text value)
                {
                    auto digits = to_string(hstring(trim(value)));
                    uint16_t number{};
                    auto end = digits.data() + digits.size();
                    auto parsed = std::from_chars(digits.data(), end, number);
                    if (parsed.ec != std::errc{} || parsed.ptr != end) throw hresult_invalid_argument();
                    return number;
                };
                auto split = argument.find(L',');
                auto major = version(argument.substr(0, split));
                auto present = split == Text::npos ? Api::IsApiContractPresent(name, major) :
                    Api::IsApiContractPresent(name, major, version(argument.substr(split + 1)));
                return present == (test == L"IsApiContractPresent");
            }
            throw hresult_invalid_argument(hstring(expression));
        }

        bool ignored(Scope const& scope, Text name)
        {
            auto colon = name.find(L':');
            return scope.ignored.contains(colon == Text::npos ? hstring{} : hstring(name.substr(0, colon)));
        }

        void namespaces(Node& node, std::shared_ptr<Scope const> const& inherited)
        {
            auto mutableScope = std::shared_ptr<Scope>{};
            auto change = [&]() -> Scope&
            {
                if (!mutableScope) mutableScope = std::make_shared<Scope>(*inherited);
                return *mutableScope;
            };
            std::erase_if(node.attributes, [&](Attribute const& a)
            {
                auto name = Text(a.name);
                if (name == L"xmlns" || name.starts_with(L"xmlns:"))
                {
                    auto prefix = name == L"xmlns" ? hstring{} : hstring(local(name));
                    auto value = Text(a.value);
                    auto question = value.find(L'?');
                    auto& scope = change();
                    scope.prefixes[prefix] = hstring(value.substr(0, question));
                    scope.ignored.erase(prefix);
                    if (question != Text::npos && !enabled(value.substr(question + 1))) scope.ignored.insert(prefix);
                    return true;
                }
                if (name == L"xml:space")
                {
                    if (a.value != L"default" && a.value != L"preserve") throw hresult_invalid_argument(a.value);
                    change().preserve = a.value == L"preserve";
                    return true;
                }
                return false;
            });
            for (auto const& a : node.attributes)
            {
                if (local(a.name) != L"Ignorable" || Text(a.name).find(L':') == Text::npos ||
                    (mutableScope ? *mutableScope : *inherited).uri(a.name) != compatibility) continue;
                auto list = trim(a.value);
                while (!list.empty())
                {
                    auto end = list.find_first_of(space);
                    change().ignored.emplace(list.substr(0, end));
                    if (end == Text::npos) break;
                    list = trim(list.substr(end));
                }
            }
            node.scope = mutableScope ? mutableScope : inherited;
            std::erase_if(node.attributes, [&](Attribute const& a)
            {
                auto name = Text(a.name);
                return name.find(L':') != Text::npos && !name.starts_with(L"xml:") &&
                    (ignored(*node.scope, name) || node.scope->uri(name) == compatibility);
            });
        }

        void normalize(Node& node)
        {
            if (node.scope->preserve) return;
            for (size_t i = 0; i < node.children.size(); ++i)
            {
                auto& child = *node.children[i];
                if (!child.is_text()) continue;
                std::wstring text;
                bool blank{};
                for (wchar_t ch : child.text)
                {
                    if (space.find(ch) != Text::npos) { blank = true; continue; }
                    if (blank && (!text.empty() || i)) text += L' ';
                    text += ch;
                    blank = false;
                }
                if (!text.empty() && blank && i + 1 < node.children.size()) text += L' ';
                child.text = hstring(text);
            }
            std::erase_if(node.children, [](auto const& child) { return child->is_text() && child->text.empty(); });
        }
    }

    Text xml_diagnostic(HRESULT result) noexcept
    {
        static constexpr std::pair<HRESULT, std::wstring_view> diagnostics[]{
#include "XmlLiteMessages.inc"
        };
        for (auto const& [code, message] : diagnostics)
            if (code == result) return message;
        return {};
    }

    std::shared_ptr<Node> parse(std::span<uint8_t const> bytes, bool utf16, Position& position)
    {
        if (bytes.empty() || bytes.size() > UINT32_MAX) throw hresult_invalid_argument();
        com_ptr<IStream> stream;
        check_hresult(CreateStreamOnHGlobal(nullptr, TRUE, stream.put()));
        check_hresult(stream->Write(bytes.data(), static_cast<ULONG>(bytes.size()), nullptr));
        check_hresult(stream->Seek({}, STREAM_SEEK_SET, nullptr));
        com_ptr<IXmlReader> reader;
        check_hresult(CreateXmlReader(__uuidof(IXmlReader), reader.put_void(), nullptr));
        check_hresult(reader->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit));
        check_hresult(reader->SetProperty(XmlReaderProperty_MaxElementDepth, 128));
        com_ptr<IXmlReaderInput> input;
        if (utf16)
            check_hresult(CreateXmlReaderInputWithEncodingName(stream.get(), nullptr, L"utf-16", FALSE, nullptr, input.put()));
        check_hresult(reader->SetInput(input ? static_cast<::IUnknown*>(input.get()) : stream.get()));

        auto locate = [&]
        {
            UINT line{}, column{};
            reader->GetLineNumber(&line);
            reader->GetLinePosition(&column);
            position = { line ? line : 1, column ? column : 1 };
            return position;
        };
        auto read = [&](bool name)
        {
            wchar_t const* value{};
            UINT count{};
            check_hresult(name ? reader->GetQualifiedName(&value, &count) : reader->GetValue(&value, &count));
            return count ? hstring(value, count) : hstring{};
        };
        std::shared_ptr<Node> root;
        std::vector<std::shared_ptr<Node>> stack;
        unsigned skip{};
        for (;;)
        {
            XmlNodeType kind{};
            HRESULT hr = reader->Read(&kind);
            locate();
            check_hresult(hr);
            if (hr == S_FALSE) break;
            if (skip)
            {
                if (kind == XmlNodeType_Element && !reader->IsEmptyElement()) ++skip;
                if (kind == XmlNodeType_EndElement) --skip;
                continue;
            }
            if (kind == XmlNodeType_Element)
            {
                auto node = std::make_shared<Node>();
                node->name = read(true);
                node->position = position;
                auto empty = reader->IsEmptyElement();
                for (hr = reader->MoveToFirstAttribute(); hr == S_OK; hr = reader->MoveToNextAttribute())
                    node->attributes.push_back({ locate(), read(true), read(false) });
                check_hresult(hr);
                check_hresult(reader->MoveToElement());
                namespaces(*node, stack.empty() ? std::make_shared<Scope>() : stack.back()->scope);
                if (ignored(*node->scope, node->name)) { skip = empty ? 0 : 1; continue; }
                if (!stack.empty()) stack.back()->children.push_back(node);
                else if (!root) root = node;
                else throw hresult_invalid_argument();
                if (!empty) stack.push_back(std::move(node));
            }
            else if (kind == XmlNodeType_EndElement)
            {
                if (stack.empty()) throw hresult_invalid_argument();
                normalize(*stack.back());
                stack.pop_back();
            }
            else if (!stack.empty() && (kind == XmlNodeType_Text || kind == XmlNodeType_CDATA || kind == XmlNodeType_Whitespace))
            {
                auto& children = stack.back()->children;
                if (!children.empty() && children.back()->is_text()) children.back()->text = children.back()->text + read(false);
                else
                {
                    auto node = std::make_shared<Node>();
                    node->position = position;
                    node->scope = stack.back()->scope;
                    node->text = read(false);
                    children.push_back(std::move(node));
                }
            }
        }
        if (!root || !stack.empty() || skip) throw hresult_invalid_argument();
        return root;
    }

    bool is_extension(Text value) { return value.starts_with(L'{') && !value.starts_with(L"{}"); }

    Node extension(Node const& owner, Attribute const& attribute)
    {
        auto value = Text(attribute.value);
        if (!value.ends_with(L'}')) throw hresult_invalid_argument(attribute.value);
        value = trim(value.substr(1, value.size() - 2));
        auto length = value.find_first_of(space);
        auto name = value.substr(0, length);
        if (name.empty() || name.find_first_of(L".,={}\'\"") != Text::npos)
            throw hresult_invalid_argument(L"Invalid extension '" + hstring(name) + L"'");
        Node result{ attribute.position, owner.scope, hstring(name) };
        if (length == Text::npos) return result;
        value = trim(value.substr(length));
        while (!value.empty())
        {
            // Only an unquoted, top-level comma separates arguments. Preserve
            // nested expressions for the target member's own conversion.
            size_t end{}, equals = Text::npos;
            unsigned depth{};
            wchar_t quote{};
            for (; end != value.size(); ++end)
            {
                auto c = value[end];
                if (c == L'\\')
                {
                    if (++end == value.size()) throw hresult_invalid_argument(attribute.value);
                }
                else if (quote) { if (c == quote) quote = 0; }
                else if (c == L'\'' || c == L'"') quote = c;
                else if (c == L'{') { if (++depth > 64) throw hresult_invalid_argument(); }
                else if (c == L'}') { if (!depth) throw hresult_invalid_argument(attribute.value); --depth; }
                else if (!depth && c == L',') break;
                else if (!depth && c == L'=' && equals == Text::npos) equals = end;
            }
            if (quote || depth || end == 0) throw hresult_invalid_argument(attribute.value);
            auto item = value.substr(0, end);
            auto key = equals == Text::npos ? Text{} : trim(item.substr(0, equals));
            if ((equals != Text::npos && key.empty()) || (key.empty() && !result.attributes.empty()))
                throw hresult_invalid_argument(attribute.value);
            auto arg = trim(equals == Text::npos ? item : item.substr(equals + 1));
            if (arg.empty()) throw hresult_invalid_argument(attribute.value);
            hstring text(arg);
            if (!is_extension(arg))
            {
                bool quoted = arg.front() == L'\'' || arg.front() == L'"';
                if (quoted)
                {
                    if (arg.size() < 2 || arg.back() != arg.front()) throw hresult_invalid_argument(attribute.value);
                    arg = arg.substr(1, arg.size() - 2);
                }
                std::wstring literal;
                for (size_t i = 0; i < arg.size(); ++i)
                {
                    if (arg[i] == L'\\')
                    {
                        if (++i == arg.size()) break;
                    }
                    else if (!quoted && (arg[i] == L'\'' || arg[i] == L'"')) throw hresult_invalid_argument(attribute.value);
                    literal += arg[i];
                }
                if (is_extension(literal)) literal.insert(0, L"{}");
                text = hstring(literal);
            }
            result.attributes.push_back({ attribute.position, hstring(key), text });
            if (end == value.size()) break;
            value = trim(value.substr(end + 1));
            if (value.empty()) throw hresult_invalid_argument(attribute.value);
        }
        return result;
    }

    Type Schema::lookup(hstring const& full) const
    {
        if (auto value = resolve(full)) return value;
        return provider ? provider.GetXamlType(full) : nullptr;
    }

    namespace
    {
        struct Names
        {
            std::map<Text, Text> byName;
            std::map<Text, uint16_t> stable;

            Names()
            {
                constexpr Text known[]{
#include "WinUI.xamlNames.g.inl"
                };
                for (auto full : known) byName.emplace(full.substr(full.rfind(L'.') + 1), full);
                auto name = [](uint16_t id) -> Text
                {
                    switch (id)
                    {
#include "WinUI.names.g.inl"
                    default: return {};
                    }
                };
                for (uint16_t id = 1; id < 0x8000; ++id)
                {
                    auto full = name(id);
                    if (full.empty()) continue;
                    stable.emplace(full, id);
                    byName.emplace(full.substr(full.rfind(L'.') + 1), full);
                }
                for (Text full : { L"Windows.Foundation.Point", L"Windows.Foundation.Rect", L"Windows.Foundation.Size",
                    L"Windows.Foundation.Uri", L"Windows.Foundation.TimeSpan", L"Windows.UI.Color", L"Windows.UI.Text.FontWeight" })
                    byName.emplace(full.substr(full.rfind(L'.') + 1), full);
            }
        };

        Names const& table()
        {
            static Names const names;
            return names;
        }
    }

    uint16_t stable_type(Text full)
    {
        auto const& names = table().stable;
        auto it = names.find(full);
        return it == names.end() ? 0 : it->second;
    }

    hstring Schema::full_name(Scope const& scope, Text name) const
    {
        auto ns = scope.uri(name);
        auto shortName = local(name);
        if (ns == language)
        {
            for (Text primitive : { L"String", L"Boolean", L"Double", L"Int32", L"Int64", L"Object", L"Single", L"Byte", L"UInt32" })
                if (shortName == primitive) return hstring(primitive);
        }
        if (ns == presentation || ns == L"http://schemas.microsoft.com/client/2007")
        {
            auto const& names = table().byName;
            if (auto it = names.find(shortName); it != names.end()) return hstring(it->second);
        }
        else if (ns.starts_with(L"using:")) return hstring(ns.substr(6)) + L"." + hstring(shortName);
        else if (provider)
        {
            for (auto const& entry : provider.GetXmlnsDefinitions())
                if (entry.XmlNamespace == ns) return entry.Namespace + L"." + hstring(shortName);
        }
        throw hresult_invalid_argument(L"Unknown type '" + hstring(name) + L"'");
    }

    Type Schema::type(Node const& node, bool extension) const
    {
        auto full = full_name(*node.scope, node.name);
        auto value = lookup(full);
        if (!value && extension) value = lookup(full + L"Extension");
        if (!value) throw hresult_invalid_argument(L"Unknown type '" + node.name + L"'");
        return value;
    }

    Member Schema::member(Type const& owner, Scope const& scope, Text name) const
    {
        auto dot = name.find(L'.');
        auto declaring = owner;
        if (dot != Text::npos)
        {
            declaring = lookup(full_name(scope, name.substr(0, dot)));
            name.remove_prefix(dot + 1);
        }
        if (declaring)
        {
            if (auto result = declaring.GetMember(hstring(local(name))))
            {
                if (dot == Text::npos || result.IsAttachable()) return result;
                for (auto base = owner; base; base = base.BaseType())
                    if (base.FullName() == declaring.FullName()) return result;
            }
        }
        throw hresult_invalid_argument(L"Unknown member '" + hstring(name) + L"' on '" + owner.FullName() + L"'");
    }

    Member Schema::property_path(Scope const& scope, Text name, hstring const& defaultOwner) const
    {
        if (name.starts_with(L'(') && name.ends_with(L')')) name = name.substr(1, name.size() - 2);
        auto dot = name.find(L'.');
        auto owner = dot == Text::npos ? defaultOwner : full_name(scope, name.substr(0, dot));
        if (auto type = lookup(owner))
            if (auto result = type.GetMember(hstring(name.substr(dot == Text::npos ? 0 : dot + 1)))) return result;
        throw hresult_invalid_argument(L"Unknown property '" + hstring(name) + L"'");
    }

    Property const* Schema::descriptor_for(Member const& member)
    {
        if (!member || !member.IsDependencyProperty()) return nullptr;
        auto owner = member.TargetType();
        if (!owner) return nullptr;
        auto full = owner.FullName();
        auto name = member.Name();
        for (auto key : properties)
            if (key->owner == full && key->name == name) return key;
        return nullptr;
    }

    Member Schema::attribute_member(Type const& owner, Node const& node, Attribute const& attribute) const
    {
        auto name = attribute.name;
        if (name == L"xml:lang") name = L"Language";
        else if (Text(name).find(L':') != Text::npos && node.scope->uri(name) == language)
            throw hresult_invalid_argument(L"Invalid directive '" + name + L"'");
        if (name.empty())
        {
            if (owner.FullName() == name_of<xaml::Data::Binding>()) name = L"Path";
            else if (owner.FullName() == name_of<xaml::Data::RelativeSource>()) name = L"Mode";
            else if (auto content = owner.ContentProperty()) return content;
            else throw hresult_invalid_argument(node.name);
        }
        return member(owner, *node.scope, name);
    }

    hstring Schema::member_key(Member const& field)
    {
        if (field.IsAttachable())
            if (auto owner = field.TargetType()) return owner.FullName() + L"." + field.Name();
        return field.Name();
    }

    Schema::Localized Schema::localized(Type const& owner, Scope const& scope, hstring const& uid) const
    {
        namespace mrt = winrt::Microsoft::Windows::ApplicationModel::Resources;
        if (uid.empty()) throw hresult_invalid_argument();
        auto address = winrt::Windows::Foundation::Uri(L"ms-resource:///Resources/", uid);
        if (address.SchemeName() != L"ms-resource") throw hresult_invalid_argument(uid);
        mrt::ResourceMap resources{ nullptr };
        try
        {
            auto manager = xaml::implementation::ResourceManagerRequestedEventArgs::request();
            resources = manager.MainResourceMap().TryGetSubtree(address.AbsoluteUri());
        }
        catch (hresult_error const& error)
        {
            // Unpackaged hosts can use the XAML defaults without a PRI.
            if (error.code() == E_OUTOFMEMORY) throw;
            return {};
        }
        Localized values;
        if (!resources) return values;
        auto count = resources.ResourceCount();
        for (uint32_t i = 0; i < count; ++i)
        {
            auto item = resources.GetValueByIndex(i);
            auto key = item.Key();
            auto name = Text(key);
            Member field{ nullptr };
            if (name.starts_with(L'['))
            {
                // MakePri can emit [using:Namespace]Owner/Property for an attached member.
                auto end = name.find(L']');
                if (end == Text::npos) throw hresult_invalid_argument(key);
                auto qualified = scope;
                qualified.prefixes[L"resource"] = hstring(name.substr(1, end - 1));
                std::wstring suffix(name.substr(end + 1));
                std::replace(suffix.begin(), suffix.end(), L'/', L'.');
                field = member(owner, qualified, L"resource:" + suffix);
            }
            else field = member(owner, scope, name);
            values.emplace(member_key(field), std::pair{ field, item.Value().ValueAsString() });
        }
        return values;
    }

    bool Schema::populate_member(Member const& field, Node const& child) const
    {
        auto target = field.Type();
        if (!target) throw hresult_invalid_argument(field.Name());
        if (child.is_text() && target.FullName() == name_of<xaml::Media::TransformCollection>()) return false;
        if (!target.IsCollection() && !target.IsDictionary() &&
            !Text(target.FullName()).starts_with(L"Windows.Foundation.Collections.IMap")) return false;
        if (!field.IsReadOnly() && !child.directive(L"Key") && child.scope->directive(child.name, L"Null")) return false;
        return field.IsReadOnly() || child.is_text() || child.directive(L"Key") ||
            full_name(*child.scope, child.name) != target.FullName();
    }

    TypeName type_name(hstring const& full)
    {
        using Kind = winrt::Windows::UI::Xaml::Interop::TypeKind;
        return { full, Text(full).find(L'.') == Text::npos ? Kind::Primitive : Kind::Metadata };
    }

    static xaml::Media::MatrixTransform matrix_transform(Text text)
    {
        xaml::Media::MatrixTransform result;
        auto first = text.find_first_not_of(space);
        if (first == Text::npos) throw hresult_invalid_argument(L"Missing transform matrix");
        text.remove_prefix(first);
        if (text == L"Identity") return result;

        // The matrix converter reads six floats and leaves any suffix alone.
        std::array<float, 6> values{};
        auto input = to_string(text);
        std::string_view remaining(input);
        constexpr std::string_view whitespace = " \t\n\r";
        for (auto& value : values)
        {
            remaining.remove_prefix(std::min(remaining.find_first_not_of(whitespace), remaining.size()));
            if (remaining.starts_with(','))
            {
                remaining.remove_prefix(1);
                remaining.remove_prefix(std::min(remaining.find_first_not_of(whitespace), remaining.size()));
            }
            if (remaining.starts_with('+')) remaining.remove_prefix(1);
            auto parsed = std::from_chars(remaining.data(), remaining.data() + remaining.size(), value);
            if (parsed.ec != std::errc{} || !std::isfinite(value)) throw hresult_invalid_argument(L"Invalid transform matrix");
            remaining.remove_prefix(parsed.ptr - remaining.data());
        }
        result.Matrix({ values[0], values[1], values[2], values[3], values[4], values[5] });
        return result;
    }

    static xaml::Media::TransformCollection transform_collection(Text input)
    {
        auto failed = [&] { return hresult_invalid_argument(L"Failed to parse initialization string '" + hstring(input) + L"'."); };
        auto remaining = trim(input);
        if (remaining.empty()) throw failed();
        std::vector<std::wstring> items;
        for (;;)
        {
            wchar_t quote = remaining.front() == L'\'' || remaining.front() == L'"' ? remaining.front() : 0;
            if (quote) remaining.remove_prefix(1);
            std::wstring item;
            size_t end{};
            for (; end < remaining.size(); ++end)
            {
                auto c = remaining[end];
                if (c == L'\\')
                {
                    if (++end == remaining.size()) throw failed();
                    c = remaining[end];
                }
                else if (c == (quote ? quote : L',')) break;
                else if (c == L'\'' || c == L'"' || (!quote && (c == L'[' || c == L']'))) throw failed();
                item.push_back(c);
            }
            if (quote && end == remaining.size()) throw failed();
            auto value = quote ? Text(item) : trim(item);
            if (value.empty()) throw failed();
            items.emplace_back(value);
            remaining = trim(remaining.substr(end + (quote ? 1 : 0)));
            if (remaining.empty()) break;
            if (!remaining.starts_with(L',')) throw failed();
            remaining = trim(remaining.substr(1));
            if (remaining.empty()) throw failed();
        }

        xaml::Media::TransformCollection result;
        for (auto const& item : items) result.Append(matrix_transform(item));
        return result;
    }

    Object literal(TypeName const& type, hstring const& value)
    {
        if (type.Name == L"Object" || type.Name == L"String") return box_value(value);
        if (type.Name == name_of<xaml::Media::Transform>() || type.Name == name_of<xaml::Media::MatrixTransform>())
            return matrix_transform(value);
        if (type.Name == name_of<xaml::Media::TransformCollection>()) return transform_collection(value);
        if (type.Name == name_of<xaml::PropertyPath>()) return xaml::PropertyPath(value);
        if (type.Name == L"Double" && value == L"Auto") return box_value(double(NAN));
        return xaml::Markup::implementation::XamlBindingHelper::ConvertValue(type, box_value(value));
    }

    Object typed_literal(Type const& type, hstring const& value, winrt::Windows::Foundation::Uri const& base)
    {
        using Uri = winrt::Windows::Foundation::Uri;
        if (!type) throw hresult_invalid_argument();
        auto name = type.FullName();
        if (name == name_of<Uri>()) return Uri(base ? base.AbsoluteUri() : hstring(L"ms-appx:///"), value);
        if (name == name_of<xaml::Media::ImageSource>() || name == name_of<xaml::Media::Imaging::BitmapImage>())
        {
            if (value.empty()) return nullptr;
            if (base) return xaml::Media::Imaging::BitmapImage(Uri(base.AbsoluteUri(), value));
            auto relative = Text(value);
            if (relative.starts_with(L'/') && !relative.starts_with(L"//")) relative.remove_prefix(1);
            return xaml::Media::Imaging::BitmapImage(Uri(L"ms-resource:///Files/", hstring(relative)));
        }
        if (name == name_of<xaml::TargetPropertyPath>())
        {
            xaml::TargetPropertyPath path;
            path.Path(xaml::PropertyPath(value));
            return path;
        }
        if (Text(name).find(L'.') != Text::npos && !Text(name).starts_with(L"Microsoft.UI.") &&
            !Text(name).starts_with(L"Windows.")) return type.CreateFromString(value);
        return literal(type.UnderlyingType(), value);
    }
}
