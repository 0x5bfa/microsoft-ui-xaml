// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Private.Controls.h>
#include "Controls.ScrollingZoomCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingZoomCompletedEventArgs : ScrollingZoomCompletedEventArgsT<ScrollingZoomCompletedEventArgs>
    {
        using Result = UI::Private::Controls::ScrollPresenterViewChangeResult;
        Result result;
        explicit ScrollingZoomCompletedEventArgs(int32_t correlation, Result status = Result::Completed);
        int32_t CorrelationId();

    private:
        int32_t id;
    };
}
