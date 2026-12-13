// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs : LayoutsTestHooksLinedFlowLayoutItemLockedEventArgsT<LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs>
    {
        LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs(int32_t item, int32_t line) : item(item), line(line) {}
        int32_t ItemIndex() { return item; }
        int32_t LineIndex() { return line; }
        int32_t item, line;
    };
}
