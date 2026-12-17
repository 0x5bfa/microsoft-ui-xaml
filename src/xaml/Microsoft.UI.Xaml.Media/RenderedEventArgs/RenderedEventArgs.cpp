// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.RenderedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    RenderedEventArgs::RenderedEventArgs(Span time) : value(time) {}

    RenderedEventArgs::Span RenderedEventArgs::FrameDuration() { return value; }
}
