// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewSortedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewSortedEventArgs : mux::runtime::Tracked<TableViewSortedEventArgs, TableViewSortedEventArgsT<TableViewSortedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TableViewSortedEventArgs(Tabular::TableViewColumn const& column, Tabular::SortDirection direction)
            : direction(direction) { m_column.set(column); }
        Tabular::TableViewColumn Column() { return m_column.get(); }
        Tabular::SortDirection Direction() { return direction; }
    private:
        Tabular::SortDirection direction;
        mux::runtime::tracker_ref<Tabular::TableViewColumn> m_column{ tracking };
    };
}
