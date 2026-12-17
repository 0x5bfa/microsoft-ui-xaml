// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RefreshStateChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RefreshStateChangedEventArgs : RefreshStateChangedEventArgsT<RefreshStateChangedEventArgs>
    {
        RefreshStateChangedEventArgs(RefreshVisualizerState previous, RefreshVisualizerState current) :
            previous(previous), current(current) {}
        RefreshVisualizerState OldState() const { return previous; }
        RefreshVisualizerState NewState() const { return current; }

    private:
        RefreshVisualizerState previous, current;
    };
}
