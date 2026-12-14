// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Private.Controls.h>
#include "Controls.ScrollingScrollCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingScrollCompletedEventArgs : ScrollingScrollCompletedEventArgsT<ScrollingScrollCompletedEventArgs>
    {
        using Result = UI::Private::Controls::ScrollPresenterViewChangeResult;
        Result result;
        explicit ScrollingScrollCompletedEventArgs(int32_t correlation, Result status = Result::Completed) :
            result(status), id(correlation) {}
        int32_t CorrelationId() { return id; }

    private:
        int32_t id;
    };
}
