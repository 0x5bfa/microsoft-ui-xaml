// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.RenderingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    RenderingEventArgs::RenderingEventArgs(Span time) : value(time) {}

    RenderingEventArgs::Span RenderingEventArgs::RenderingTime() { return value; }
}
