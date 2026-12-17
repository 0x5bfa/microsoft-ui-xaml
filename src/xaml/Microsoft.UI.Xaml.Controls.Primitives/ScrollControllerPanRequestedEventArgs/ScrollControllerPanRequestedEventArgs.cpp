// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.ScrollControllerPanRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ScrollControllerPanRequestedEventArgs::ScrollControllerPanRequestedEventArgs(UI::Input::PointerPoint const& value) : point(value) {}

    UI::Input::PointerPoint ScrollControllerPanRequestedEventArgs::PointerPoint() { return point; }

    bool ScrollControllerPanRequestedEventArgs::Handled() { return handled; }

    void ScrollControllerPanRequestedEventArgs::Handled(bool value) { handled = value; }
}
