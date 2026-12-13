// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnimatedVisualPlayer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AnimatedVisualPlayer : generated::AnimatedVisualPlayerT<AnimatedVisualPlayer>
    {
        static bool DefaultAutoPlay() { return true; }
        static double DefaultPlaybackRate() { return 1; }
        static Media::Stretch DefaultStretch() { return Media::Stretch::Uniform; }
        using Action = winrt::Windows::Foundation::IAsyncAction;

        ~AnimatedVisualPlayer();
        UI::Composition::CompositionObject ProgressObject();
        Action PlayAsync(double from, double to, bool looped);
        void Pause();
        void Resume();
        void SetProgress(double value);
        void Stop();
        Size MeasureOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        void loaded(bool, bool) override;
        Visuals children() override { return fallback.get() ? Visuals{ fallback.get() } : Visuals{}; }
        Peer OnCreateAutomationPeer() override;
        void replaced(Property const&, Object const&, Object const&) override;
    private:
        struct Play
        {
            handle done{ CreateEventW(nullptr, TRUE, FALSE, nullptr) };
            float from{}, to{};
            bool looped{}, paused{}, started{};
            UI::Composition::AnimationController controller{ nullptr };
            UI::Composition::CompositionScopedBatch batch{ nullptr };
            event_token completion{};
        };
        void content();
        void show_fallback(bool);
        void animations(bool);
        void start(std::shared_ptr<Play> const&);
        void finish();
        void playback();
        UI::Composition::CompositionPropertySet progress{ nullptr };
        mux::runtime::tracker_ref<Controls::IAnimatedVisual> visual{ tracking };
        mux::runtime::tracker_ref<Visual> fallback{ tracking };
        Controls::IDynamicAnimatedVisualSource::AnimatedVisualInvalidated_revoker invalidated;
        std::shared_ptr<Play> playing;
        uint64_t revision{}, request{};
        bool created{}, hidden{}, failed{};
    };
}
