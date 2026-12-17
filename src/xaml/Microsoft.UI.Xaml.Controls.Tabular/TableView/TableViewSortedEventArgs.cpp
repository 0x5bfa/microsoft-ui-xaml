// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Tabular.TableViewSortedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewSortedEventArgs::TableViewSortedEventArgs(Tabular::TableViewColumn const& column, Tabular::SortDirection direction) : direction(direction) { m_column.set(column); }

    Tabular::TableViewColumn TableViewSortedEventArgs::Column() { return m_column.get(); }

    Tabular::SortDirection TableViewSortedEventArgs::Direction() { return direction; }
}
