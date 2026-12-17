// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "VisualStateGroup.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    void VisualStateGroup::stop()
    {
            if (auto story = running.get())
            {
                running.set(nullptr);
                if (completion) story.Completed(std::exchange(completion, event_token{}));
                story.Stop();
            }
        }

    hstring VisualStateGroup::Name() { return name; }

    VisualStateGroup::TransitionList VisualStateGroup::Transitions()
    {
            if (!transitions.get()) transitions.set(make<mux::runtime::ObjectVector<Xaml::VisualTransition>>());
            return transitions.get();
        }

    VisualStateGroup::StateList VisualStateGroup::States()
    {
            if (!states.get()) states.set(make<mux::runtime::ObjectVector<Xaml::VisualState>>());
            return states.get();
        }

    Xaml::VisualState VisualStateGroup::CurrentState() { return current.get(); }
}
