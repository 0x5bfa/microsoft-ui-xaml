// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextCommandBarFlyout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextCommandBarFlyout : generated::TextCommandBarFlyoutT<TextCommandBarFlyout>
    {
        TextCommandBarFlyout();
        void dismissed() override;
    private:
        void populate();
        void add_proofing(Primitives::FlyoutBase const&);
        void watch(Controls::MenuFlyoutItemBase const&);
        std::vector<Controls::MenuFlyoutItem::Click_revoker> proofingClicks;
        weak_ref<Controls::AppBarButton> proofingButton;
    };
}
