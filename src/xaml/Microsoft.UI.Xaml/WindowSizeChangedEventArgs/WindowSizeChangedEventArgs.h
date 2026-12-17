// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowSizeChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowSizeChangedEventArgs : WindowSizeChangedEventArgsT<WindowSizeChangedEventArgs>
    {
        explicit WindowSizeChangedEventArgs(winrt::Windows::Foundation::Size const& value);
        winrt::Windows::Foundation::Size Size() const;
        bool Handled() const;
        void Handled(bool value);

    private:
        winrt::Windows::Foundation::Size size;
        bool handled{};
    };
}
