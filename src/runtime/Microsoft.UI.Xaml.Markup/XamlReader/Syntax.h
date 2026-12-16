// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Markup/MarkupExtension/MarkupServices.h"
#include "runtime/Microsoft.UI.Xaml.XamlTypeInfo/Metadata/Metadata.h"

namespace mux::runtime::markup::syntax
{
    using winrt::hstring;
    using Text = std::wstring_view;
    using Member = xaml::Markup::IXamlMember;
    using Provider = xaml::Markup::IXamlMetadataProvider;
    constexpr Text presentation = L"http://schemas.microsoft.com/winfx/2006/xaml/presentation";
    constexpr Text language = L"http://schemas.microsoft.com/winfx/2006/xaml";
    constexpr Text space = L" \t\n\r";

    Text trim(Text text);
    Text local(Text name);
    struct Position { uint32_t line{ 1 }, column{ 1 }; };
    struct Scope
    {
        Namespaces prefixes;
        std::set<hstring> ignored;
        bool preserve{};
        Text uri(Text name) const;
        bool directive(Text name, Text keyword) const;
    };

    struct Attribute
    {
        Position position;
        hstring name, value;
    };

    // A template retains just its syntax and lexical namespace bindings. No
    // projected instances or metadata providers are owned by the document.
    struct Node
    {
        Position position;
        std::shared_ptr<Scope const> scope;
        hstring name, text;
        std::vector<Attribute> attributes;
        std::vector<std::shared_ptr<Node>> children;

        bool is_text() const { return name.empty(); }
        bool is_property() const { return Text(name).find(L'.') != Text::npos; }
        Attribute const* directive(Text keyword) const;
        std::shared_ptr<Node> deferred_body(hstring& key, bool& initial) const;
    };

    std::shared_ptr<Node> parse(std::span<uint8_t const> bytes, bool utf16, Position& position);
    Text xml_diagnostic(HRESULT result) noexcept;
    Node extension(Node const& owner, Attribute const& attribute);
    bool is_extension(Text value);

    struct Schema
    {
        using Localized = std::map<hstring, std::pair<Member, hstring>>;
        Provider provider{ nullptr };
        Type lookup(hstring const& full) const;
        hstring full_name(Scope const& scope, Text name) const;
        Type type(Node const& node, bool extension = false) const;
        Member member(Type const& owner, Scope const& scope, Text name) const;
        Member property_path(Scope const& scope, Text name, hstring const& defaultOwner) const;
        Member attribute_member(Type const& owner, Node const& node, Attribute const& attribute) const;
        Localized localized(Type const& owner, Scope const& scope, hstring const& uid) const;
        bool populate_member(Member const& field, Node const& child) const;
        static hstring member_key(Member const& field);
        static Property const* descriptor_for(Member const& member);
    };

    Object literal(TypeName const& type, hstring const& value);
    Object typed_literal(Type const& type, hstring const& value, winrt::Windows::Foundation::Uri const& base);
    TypeName type_name(hstring const& full);
    uint16_t stable_type(Text full);
}
