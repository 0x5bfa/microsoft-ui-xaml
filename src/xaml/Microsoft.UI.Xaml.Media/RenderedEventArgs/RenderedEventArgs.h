// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.RenderedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct RenderedEventArgs : RenderedEventArgsT<RenderedEventArgs>
    {
        using Span = winrt::Windows::Foundation::TimeSpan;
        explicit RenderedEventArgs(Span time) : value(time) {}
        Span FrameDuration() { return value; }
        Span value;
    };
}
