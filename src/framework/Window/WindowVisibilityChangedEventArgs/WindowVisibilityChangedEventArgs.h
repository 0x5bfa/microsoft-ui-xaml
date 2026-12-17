// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowVisibilityChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowVisibilityChangedEventArgs : WindowVisibilityChangedEventArgsT<WindowVisibilityChangedEventArgs>
    {
        explicit WindowVisibilityChangedEventArgs(bool const& value);
        bool Visible() const;
        bool Handled() const;
        void Handled(bool value);

    private:
        bool visible;
        bool handled{};
    };
}
