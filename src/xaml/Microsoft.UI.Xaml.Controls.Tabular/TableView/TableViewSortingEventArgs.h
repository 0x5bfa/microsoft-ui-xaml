// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewSortingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewSortingEventArgs : mux::runtime::Tracked<TableViewSortingEventArgs, TableViewSortingEventArgsT<TableViewSortingEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TableViewSortingEventArgs(Tabular::TableViewColumn const& column, Tabular::SortDirection direction);
        Tabular::TableViewColumn Column();
        Tabular::SortDirection Direction();
        bool Cancel();
        void Cancel(bool value);
    private:
        Tabular::SortDirection direction;
        bool canceled{};
        mux::runtime::tracker_ref<Tabular::TableViewColumn> m_column{ tracking };
    };
}
