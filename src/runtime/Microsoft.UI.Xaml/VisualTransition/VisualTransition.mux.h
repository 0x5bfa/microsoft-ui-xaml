// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"

#include "VisualTransition.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct VisualTransition : VisualTransitionT<VisualTransition, DependencyObject>
    {
        using Story = Xaml::Media::Animation::Storyboard;
        using Easing = Xaml::Media::Animation::EasingFunctionBase;
        hstring From() { return from; }
        void From(hstring const& value) { from = value; }
        hstring To() { return to; }
        void To(hstring const& value) { to = value; }
        Duration GeneratedDuration() { return duration; }
        void GeneratedDuration(Duration const& value) { duration = value; }
        Story Storyboard() { return story.get(); }
        void Storyboard(Story const& value) { story.set(value); }
        Easing GeneratedEasingFunction() { return easing.get(); }
        void GeneratedEasingFunction(Easing const& value) { easing.set(value); }
        Duration duration{};
        hstring from, to;
        mux::runtime::tracker_ref<Story> story{ tracking };
        mux::runtime::tracker_ref<Easing> easing{ tracking };
    };
}
