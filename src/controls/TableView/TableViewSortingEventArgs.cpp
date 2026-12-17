// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Tabular.TableViewSortingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewSortingEventArgs::TableViewSortingEventArgs(Tabular::TableViewColumn const& column, Tabular::SortDirection direction) : direction(direction) { m_column.set(column); }

    Tabular::TableViewColumn TableViewSortingEventArgs::Column() { return m_column.get(); }

    Tabular::SortDirection TableViewSortingEventArgs::Direction() { return direction; }

    bool TableViewSortingEventArgs::Cancel() { return canceled; }

    void TableViewSortingEventArgs::Cancel(bool value) { canceled = value; }
}
