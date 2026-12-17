// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Tabular.TableViewColumnReorderedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewColumnReorderedEventArgs::TableViewColumnReorderedEventArgs(Tabular::TableViewColumn const& column, int32_t oldIndex, int32_t newIndex) : previous(oldIndex), current(newIndex) { m_column.set(column); }

    Tabular::TableViewColumn TableViewColumnReorderedEventArgs::Column() { return m_column.get(); }

    int32_t TableViewColumnReorderedEventArgs::OldIndex() { return previous; }

    int32_t TableViewColumnReorderedEventArgs::NewIndex() { return current; }
}
