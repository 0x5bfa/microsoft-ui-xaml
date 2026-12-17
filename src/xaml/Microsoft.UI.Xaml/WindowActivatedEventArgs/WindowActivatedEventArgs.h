// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowActivatedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowActivatedEventArgs : WindowActivatedEventArgsT<WindowActivatedEventArgs>
    {
        explicit WindowActivatedEventArgs(Xaml::WindowActivationState const& value);
        Xaml::WindowActivationState WindowActivationState() const;
        bool Handled() const;
        void Handled(bool value);

    private:
        Xaml::WindowActivationState state;
        bool handled{};
    };
}
