// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.SplitViewPaneClosingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool SplitViewPaneClosingEventArgs::Cancel() const { return cancelled; }

    void SplitViewPaneClosingEventArgs::Cancel(bool value) { cancelled = value; }
}
