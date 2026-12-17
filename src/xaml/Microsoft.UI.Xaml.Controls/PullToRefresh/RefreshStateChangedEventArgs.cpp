// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.RefreshStateChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    RefreshStateChangedEventArgs::RefreshStateChangedEventArgs(RefreshVisualizerState previous, RefreshVisualizerState current) :
            previous(previous), current(current) {}

    RefreshVisualizerState RefreshStateChangedEventArgs::OldState() const { return previous; }

    RefreshVisualizerState RefreshStateChangedEventArgs::NewState() const { return current; }
}
