// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewSortedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewSortedEventArgs : mux::runtime::Tracked<TableViewSortedEventArgs, TableViewSortedEventArgsT<TableViewSortedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TableViewSortedEventArgs(Tabular::TableViewColumn const& column, Tabular::SortDirection direction);
        Tabular::TableViewColumn Column();
        Tabular::SortDirection Direction();
    private:
        Tabular::SortDirection direction;
        mux::runtime::tracker_ref<Tabular::TableViewColumn> m_column{ tracking };
    };
}
