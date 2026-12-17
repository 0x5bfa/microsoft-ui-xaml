// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.ResizeGripperDragDeltaEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    ResizeGripperDragDeltaEventArgs::ResizeGripperDragDeltaEventArgs(double delta, double total) : delta(delta), total(total) {}

    double ResizeGripperDragDeltaEventArgs::Delta() { return delta; }

    double ResizeGripperDragDeltaEventArgs::TotalDelta() { return total; }
}
