// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime::markup
{
    using Type = xaml::Markup::IXamlType;
    Type resolve(std::wstring_view name);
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
            bool tabular = std::wstring_view(name).starts_with(L"Microsoft.UI.Xaml.Controls.Tabular.");
            return tabular == Tabular ? resolve(name) : nullptr;
        }
        winrt::com_array<xaml::Markup::XmlnsDefinition> GetXmlnsDefinitions() { return {}; }
    };
}
