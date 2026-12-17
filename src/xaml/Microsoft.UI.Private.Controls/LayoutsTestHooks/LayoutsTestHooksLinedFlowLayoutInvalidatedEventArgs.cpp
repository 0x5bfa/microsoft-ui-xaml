// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs::LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs(Trigger value) : trigger(value) {}

    LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs::Trigger LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs::InvalidationTrigger() { return trigger; }
}
