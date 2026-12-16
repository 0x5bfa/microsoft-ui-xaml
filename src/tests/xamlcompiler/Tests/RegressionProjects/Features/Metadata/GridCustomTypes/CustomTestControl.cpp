// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#include "pch.h"
#include "CustomTestControl.h"
#include "CustomTestControl.g.cpp"

namespace winrt::Private::Tests::Controls::GridIntegrationTests::implementation
{
    Microsoft::UI::Xaml::Controls::ColumnDefinition CustomTestControl::ColumnDef() const
    {
        return m_column;
    }

    void CustomTestControl::ColumnDef(Microsoft::UI::Xaml::Controls::ColumnDefinition const& value)
    {
        m_column = value;
    }

    Microsoft::UI::Xaml::Controls::RowDefinition CustomTestControl::RowDef() const
    {
        return m_row;
    }

    void CustomTestControl::RowDef(Microsoft::UI::Xaml::Controls::RowDefinition const& value)
    {
        m_row = value;
    }

    Microsoft::UI::Xaml::Controls::ColumnDefinitionCollection CustomTestControl::ColumnDefs() const
    {
        return m_columns;
    }

    void CustomTestControl::ColumnDefs(Microsoft::UI::Xaml::Controls::ColumnDefinitionCollection const& value)
    {
        m_columns = value;
    }

    Microsoft::UI::Xaml::Controls::RowDefinitionCollection CustomTestControl::RowDefs() const
    {
        return m_rows;
    }

    void CustomTestControl::RowDefs(Microsoft::UI::Xaml::Controls::RowDefinitionCollection const& value)
    {
        m_rows = value;
    }
}
