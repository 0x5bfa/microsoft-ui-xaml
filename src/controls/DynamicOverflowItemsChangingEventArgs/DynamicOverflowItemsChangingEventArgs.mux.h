// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DynamicOverflowItemsChangingEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DynamicOverflowItemsChangingEventArgs : generated::DynamicOverflowItemsChangingEventArgsT<DynamicOverflowItemsChangingEventArgs>
    {
        DynamicOverflowItemsChangingEventArgs() = default;
        explicit DynamicOverflowItemsChangingEventArgs(CommandBarDynamicOverflowAction action) : action(action) {}
        CommandBarDynamicOverflowAction Action() const noexcept { return action; }
    private:
        CommandBarDynamicOverflowAction action{ CommandBarDynamicOverflowAction::AddingToOverflow };
    };
}
