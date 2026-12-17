// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.RenderingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct RenderingEventArgs : RenderingEventArgsT<RenderingEventArgs>
    {
        using Span = winrt::Windows::Foundation::TimeSpan;
        explicit RenderingEventArgs(Span time) : value(time) {}
        Span RenderingTime() { return value; }
        Span value;
    };
}
