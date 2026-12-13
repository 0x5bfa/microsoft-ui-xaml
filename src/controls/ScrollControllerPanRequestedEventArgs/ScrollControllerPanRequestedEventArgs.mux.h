// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ScrollControllerPanRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ScrollControllerPanRequestedEventArgs : ScrollControllerPanRequestedEventArgsT<ScrollControllerPanRequestedEventArgs>
    {
        explicit ScrollControllerPanRequestedEventArgs(UI::Input::PointerPoint const& value) : point(value) {}
        UI::Input::PointerPoint PointerPoint() { return point; }
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }

    private:
        UI::Input::PointerPoint point;
        bool handled{};
    };
}
