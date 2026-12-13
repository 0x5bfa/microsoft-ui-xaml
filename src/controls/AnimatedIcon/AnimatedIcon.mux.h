// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnimatedIcon.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AnimatedIcon : generated::AnimatedIconT<AnimatedIcon>
    {
        void prepare() override;
        Size MeasureOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        void update_fallback();
        void set_progress(hstring const&);
        hstring current;
        float segment{ 1.f };
        bool initialized{};
        mux::runtime::tracker_ref<Controls::IAnimatedVisual> animation{ tracking };
        void replaced(Property const&, Object const&, Object const&) override;
        Visuals children() override { return fallback.get() ? Visuals{ fallback.get() } : Visuals{}; }
        mux::runtime::tracker_ref<Controls::IconElement> fallback{ tracking };
    };
}
