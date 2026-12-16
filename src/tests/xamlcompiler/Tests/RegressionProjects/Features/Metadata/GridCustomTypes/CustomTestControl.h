// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "CustomTestControl.g.h"

namespace winrt::Private::Tests::Controls::GridIntegrationTests::implementation
{
    struct CustomTestControl : CustomTestControlT<CustomTestControl>
    {
        Microsoft::UI::Xaml::Controls::ColumnDefinition ColumnDef() const;
        void ColumnDef(Microsoft::UI::Xaml::Controls::ColumnDefinition const& value);
        Microsoft::UI::Xaml::Controls::RowDefinition RowDef() const;
        void RowDef(Microsoft::UI::Xaml::Controls::RowDefinition const& value);
        Microsoft::UI::Xaml::Controls::ColumnDefinitionCollection ColumnDefs() const;
        void ColumnDefs(Microsoft::UI::Xaml::Controls::ColumnDefinitionCollection const& value);
        Microsoft::UI::Xaml::Controls::RowDefinitionCollection RowDefs() const;
        void RowDefs(Microsoft::UI::Xaml::Controls::RowDefinitionCollection const& value);

    private:
        Microsoft::UI::Xaml::Controls::ColumnDefinition m_column{ nullptr };
        Microsoft::UI::Xaml::Controls::RowDefinition m_row{ nullptr };
        Microsoft::UI::Xaml::Controls::ColumnDefinitionCollection m_columns{ nullptr };
        Microsoft::UI::Xaml::Controls::RowDefinitionCollection m_rows{ nullptr };
    };
}

namespace winrt::Private::Tests::Controls::GridIntegrationTests::factory_implementation
{
    struct CustomTestControl : CustomTestControlT<CustomTestControl, implementation::CustomTestControl>
    {
    };
}
