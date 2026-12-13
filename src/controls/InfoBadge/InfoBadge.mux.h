// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InfoBadge.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InfoBadge : generated::InfoBadgeT<InfoBadge>
    {
        InfoBadge();
        static int32_t DefaultValue() { return -1; }
        Visual default_content() override;
        // The root of the built-in template already paints the chrome and applies padding.
        Xaml::Thickness inset() override { return {}; }
        void paint(Surface& surface, Rect const& area, double opacity) override
        {
            if (!visual.get()) Control::paint(surface, area, opacity);
        }
        void OnApplyTemplate() override;
        Size MeasureOverride(Size const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;

    private:
        void UpdateDefaultBrushes();
        void UpdateDisplayKind();
        void UpdateCornerRadius();
    };
}
