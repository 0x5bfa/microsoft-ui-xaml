// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs::LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs(int32_t item, int32_t line) : item(item), line(line) {}

    int32_t LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs::ItemIndex() { return item; }

    int32_t LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs::LineIndex() { return line; }
}
