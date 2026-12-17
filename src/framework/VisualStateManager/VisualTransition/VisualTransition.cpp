// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "VisualTransition.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    hstring VisualTransition::From() { return from; }

    void VisualTransition::From(hstring const& value) { from = value; }

    hstring VisualTransition::To() { return to; }

    void VisualTransition::To(hstring const& value) { to = value; }

    Duration VisualTransition::GeneratedDuration() { return duration; }

    void VisualTransition::GeneratedDuration(Duration const& value) { duration = value; }

    VisualTransition::Story VisualTransition::Storyboard() { return story.get(); }

    void VisualTransition::Storyboard(Story const& value) { story.set(value); }

    VisualTransition::Easing VisualTransition::GeneratedEasingFunction() { return easing.get(); }

    void VisualTransition::GeneratedEasingFunction(Easing const& value) { easing.set(value); }
}
