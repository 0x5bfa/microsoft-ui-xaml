// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ResizeGripperDragCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ResizeGripperDragCompletedEventArgs : ResizeGripperDragCompletedEventArgsT<ResizeGripperDragCompletedEventArgs>
    {
        ResizeGripperDragCompletedEventArgs(double total, bool canceled) : total(total), canceled(canceled) {}
        double TotalDelta() { return total; }
        bool Canceled() { return canceled; }
        double total;
        bool canceled;
    };
}
