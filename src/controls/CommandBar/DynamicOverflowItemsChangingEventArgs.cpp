// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.DynamicOverflowItemsChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    DynamicOverflowItemsChangingEventArgs::DynamicOverflowItemsChangingEventArgs(CommandBarDynamicOverflowAction action) : action(action) {}

    CommandBarDynamicOverflowAction DynamicOverflowItemsChangingEventArgs::Action() const noexcept { return action; }
}
