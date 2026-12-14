// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs : LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgsT<LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs>
    {
        using Trigger = Controls::LinedFlowLayoutInvalidationTrigger;
        explicit LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs(Trigger value) : trigger(value) {}
        Trigger InvalidationTrigger() { return trigger; }
        Trigger trigger;
    };
}
