// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"

#include "VisualTransition.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct VisualTransition : VisualTransitionT<VisualTransition, DependencyObject>
    {
        using Story = Xaml::Media::Animation::Storyboard;
        using Easing = Xaml::Media::Animation::EasingFunctionBase;
        hstring From();
        void From(hstring const& value);
        hstring To();
        void To(hstring const& value);
        Duration GeneratedDuration();
        void GeneratedDuration(Duration const& value);
        Story Storyboard();
        void Storyboard(Story const& value);
        Easing GeneratedEasingFunction();
        void GeneratedEasingFunction(Easing const& value);
        Duration duration{};
        hstring from, to;
        mux::runtime::tracker_ref<Story> story{ tracking };
        mux::runtime::tracker_ref<Easing> easing{ tracking };
    };
}
