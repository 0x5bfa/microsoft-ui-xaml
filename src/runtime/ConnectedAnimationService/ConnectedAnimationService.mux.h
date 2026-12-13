// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.ConnectedAnimationService.g.h"
#include <chrono>

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct ConnectedAnimationService : mux::runtime::Tracked<ConnectedAnimationService, ConnectedAnimationServiceT<ConnectedAnimationService, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Service = Animation::ConnectedAnimationService;
        using Effect = Animation::ConnectedAnimation;
        using Element = Xaml::UIElement;
        using Span = winrt::Windows::Foundation::TimeSpan;
        using Easing = UI::Composition::CompositionEasingFunction;
        static Service GetForCurrentView();
        Span DefaultDuration() { tracking.check_thread(); return duration; }
        void DefaultDuration(Span const& value)
        {
            tracking.check_thread();
            if (value.count() < 0) throw hresult_invalid_argument();
            duration = value;
        }
        Easing DefaultEasingFunction();
        void DefaultEasingFunction(Easing const& value) { tracking.check_thread(); easing = value; }
        Effect PrepareToAnimate(hstring const&, Element const&);
        Effect GetAnimation(hstring const&);
        void discard(Effect const&);
        void close();
        Span duration{ std::chrono::milliseconds(300) };
        Easing easing{ nullptr };
        std::map<hstring, mux::runtime::tracker_ref<Effect>> pending;
        std::map<void*, mux::runtime::tracker_ref<Effect>> active;
    };
}
