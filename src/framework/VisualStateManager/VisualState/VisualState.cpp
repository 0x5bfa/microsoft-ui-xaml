// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "VisualState.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    hstring VisualState::Name() { return name; }

    VisualState::Timeline VisualState::Storyboard() { return storyboard.get(); }

    void VisualState::Storyboard(Timeline const& value) { storyboard.set(value); }

    Xaml::SetterBaseCollection VisualState::Setters()
    {
            if (!setters.get()) setters.set(make<SetterBaseCollection>());
            return setters.get();
        }

    VisualState::Triggers VisualState::StateTriggers()
    {
            if (!triggers.get()) triggers.set(make<mux::runtime::ObjectVector<Xaml::StateTriggerBase>>());
            return triggers.get();
        }
}
