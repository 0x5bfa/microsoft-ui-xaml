// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.ScrollEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ScrollEventArgs::ScrollEventArgs(Primitives::ScrollEventType kind, double position) : type(kind), value(position) {}

    double ScrollEventArgs::NewValue() { return value; }

    Primitives::ScrollEventType ScrollEventArgs::ScrollEventType() { return type; }
}
