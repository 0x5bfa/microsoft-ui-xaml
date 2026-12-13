// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <deque>
#include <winrt/Microsoft.UI.Private.Controls.h>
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
        using Behavior = UI::Private::Controls::AnimatedIconAnimationQueueBehavior;
        void transition(hstring const&, float);
        void play(float, float, float);
        void advance();
        void cancel_batch();

        Behavior behavior{ Behavior::QueueOne };
        uint32_t queueLength{ 4 };
        float durationMultiplier{ 1.f }, speedUpMultiplier{ 7.f };
        hstring lastSegment, lastStart, lastEnd;
        hstring current, requested;
        std::deque<hstring> pending;
        UI::Composition::CompositionScopedBatch batch{ nullptr };
        UI::Composition::CompositionScopedBatch::Completed_revoker completed;
        bool accelerated{};
        float segment{ 1.f };
        bool initialized{};
        mux::runtime::tracker_ref<Controls::IAnimatedVisual> animation{ tracking };
        void replaced(Property const&, Object const&, Object const&) override;
        Visuals children() override { return fallback.get() ? Visuals{ fallback.get() } : Visuals{}; }
        mux::runtime::tracker_ref<Controls::IconElement> fallback{ tracking };
    };
}
