// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewGroupExpandingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewGroupExpandingEventArgs : mux::runtime::Tracked<TableViewGroupExpandingEventArgs, TableViewGroupExpandingEventArgsT<TableViewGroupExpandingEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TableViewGroupExpandingEventArgs(IInspectable const& key, IInspectable const& group)
        {
            m_key.set(key);
            m_group.set(group);
        }
        IInspectable GroupKey() { return m_key.get(); }
        IInspectable Group() { return m_group.get(); }
    private:
        mux::runtime::tracker_ref<IInspectable> m_key{ tracking }, m_group{ tracking };
    };
}
