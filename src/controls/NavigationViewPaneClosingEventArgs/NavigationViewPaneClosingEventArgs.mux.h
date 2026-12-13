// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationViewPaneClosingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationViewPaneClosingEventArgs :
        mux::runtime::Tracked<NavigationViewPaneClosingEventArgs,
            NavigationViewPaneClosingEventArgsT<NavigationViewPaneClosingEventArgs,
                ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit NavigationViewPaneClosingEventArgs(Controls::SplitViewPaneClosingEventArgs const& args)
        {
            splitArgs.set(args);
        }

        bool Cancel() const { return cancelled; }
        void Cancel(bool value)
        {
            cancelled = value;
            if (auto args = splitArgs.get()) args.Cancel(value);
        }

    private:
        bool cancelled{};
        mux::runtime::tracker_ref<Controls::SplitViewPaneClosingEventArgs> splitArgs{ tracking };
    };
}
