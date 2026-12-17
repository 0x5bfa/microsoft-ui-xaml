// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime::markup
{
    using Type = xaml::Markup::IXamlType;
    Type resolve(std::wstring_view name);
    Type resolve_provider_type(std::wstring_view name, bool tabular);
    bool populate(Object const& collection, Object const& item);
    void initialize();
    Object from_literal(std::wstring_view type, winrt::hstring const& text);

    template<typename Base, bool Tabular>
    struct Provider : Base
    {
        static void Initialize() { initialize(); }

        Type GetXamlType(TypeName const& name) { return GetXamlType(name.Name); }
        Type GetXamlType(winrt::hstring const& name)
        {
            return resolve_provider_type(name, Tabular);
        }
        winrt::com_array<xaml::Markup::XmlnsDefinition> GetXmlnsDefinitions() { return {}; }
    };
}
