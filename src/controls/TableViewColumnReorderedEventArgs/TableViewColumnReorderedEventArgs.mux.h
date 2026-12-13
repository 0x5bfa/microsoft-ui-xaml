// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewColumnReorderedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewColumnReorderedEventArgs : mux::runtime::Tracked<TableViewColumnReorderedEventArgs, TableViewColumnReorderedEventArgsT<TableViewColumnReorderedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TableViewColumnReorderedEventArgs(Tabular::TableViewColumn const& column, int32_t oldIndex, int32_t newIndex)
            : previous(oldIndex), current(newIndex) { m_column.set(column); }
        Tabular::TableViewColumn Column() { return m_column.get(); }
        int32_t OldIndex() { return previous; }
        int32_t NewIndex() { return current; }
    private:
        int32_t previous, current;
        mux::runtime::tracker_ref<Tabular::TableViewColumn> m_column{ tracking };
    };
}
