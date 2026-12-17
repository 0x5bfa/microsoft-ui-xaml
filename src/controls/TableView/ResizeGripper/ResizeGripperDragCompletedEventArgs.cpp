// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.ResizeGripperDragCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    ResizeGripperDragCompletedEventArgs::ResizeGripperDragCompletedEventArgs(double total, bool canceled) : total(total), canceled(canceled) {}

    double ResizeGripperDragCompletedEventArgs::TotalDelta() { return total; }

    bool ResizeGripperDragCompletedEventArgs::Canceled() { return canceled; }
}
