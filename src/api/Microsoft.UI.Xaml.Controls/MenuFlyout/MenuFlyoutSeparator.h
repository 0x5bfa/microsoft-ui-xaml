// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MenuFlyoutSeparator.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MenuFlyoutSeparator : generated::MenuFlyoutSeparatorT<MenuFlyoutSeparator>
    {
        Object initial(Property const& key) override
        {
            if (&key == &IsTabStopDescriptor || &key == &IsHitTestVisibleDescriptor) return box_value(false);
            return MenuFlyoutItemBase::initial(key);
        }
        bool actionable() const override { return false; }
        Visual default_content() override;
    };
}
