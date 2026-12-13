// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ColorChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ColorChangedEventArgs : ColorChangedEventArgsT<ColorChangedEventArgs>
    {
        using Color = winrt::Windows::UI::Color;
        ColorChangedEventArgs(Color before, Color after) : oldColor(before), newColor(after) {}
        Color OldColor() const { return oldColor; }
        Color NewColor() const { return newColor; }

    private:
        Color const oldColor, newColor;
    };
}
