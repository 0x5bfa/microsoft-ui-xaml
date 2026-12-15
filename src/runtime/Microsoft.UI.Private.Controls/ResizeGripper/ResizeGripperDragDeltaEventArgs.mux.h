// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ResizeGripperDragDeltaEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ResizeGripperDragDeltaEventArgs : ResizeGripperDragDeltaEventArgsT<ResizeGripperDragDeltaEventArgs>
    {
        ResizeGripperDragDeltaEventArgs(double delta, double total) : delta(delta), total(total) {}
        double Delta() { return delta; }
        double TotalDelta() { return total; }
        double delta, total;
    };
}
