// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ColorChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ColorChangedEventArgs::ColorChangedEventArgs(Color before, Color after) : oldColor(before), newColor(after) {}

    ColorChangedEventArgs::Color ColorChangedEventArgs::OldColor() const { return oldColor; }

    ColorChangedEventArgs::Color ColorChangedEventArgs::NewColor() const { return newColor; }
}
