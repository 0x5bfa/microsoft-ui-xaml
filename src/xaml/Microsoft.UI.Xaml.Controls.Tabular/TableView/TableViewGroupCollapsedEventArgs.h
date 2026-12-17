// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewGroupCollapsedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewGroupCollapsedEventArgs : mux::runtime::Tracked<TableViewGroupCollapsedEventArgs, TableViewGroupCollapsedEventArgsT<TableViewGroupCollapsedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TableViewGroupCollapsedEventArgs(IInspectable const& key, IInspectable const& group);
        IInspectable GroupKey();
        IInspectable Group();
    private:
        mux::runtime::tracker_ref<IInspectable> m_key{ tracking }, m_group{ tracking };
    };
}
