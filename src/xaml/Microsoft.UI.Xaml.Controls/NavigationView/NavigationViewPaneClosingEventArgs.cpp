// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.NavigationViewPaneClosingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NavigationViewPaneClosingEventArgs::NavigationViewPaneClosingEventArgs(Controls::SplitViewPaneClosingEventArgs const& args)
    {
            splitArgs.set(args);
        }

    bool NavigationViewPaneClosingEventArgs::Cancel() const { return cancelled; }

    void NavigationViewPaneClosingEventArgs::Cancel(bool value)
    {
            cancelled = value;
            if (auto args = splitArgs.get()) args.Cancel(value);
        }
}
