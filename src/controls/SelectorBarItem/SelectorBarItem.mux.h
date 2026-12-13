// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SelectorBarItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SelectorBarItem : generated::SelectorBarItemT<SelectorBarItem>
    {
        Visual default_content() override;
        Xaml::Thickness inset() override { return {}; }
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
    private:
        void update_parts();
        weak_ref<Controls::ContentPresenter> iconPart;
        weak_ref<Controls::TextBlock> textPart;
    };
}
