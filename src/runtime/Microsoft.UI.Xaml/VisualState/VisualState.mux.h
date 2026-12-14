// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "runtime/Microsoft.UI.Xaml/SetterBaseCollection/SetterBaseCollection.mux.h"

#include "VisualState.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct VisualState : generated::VisualStateT<VisualState>
    {
        struct Change
        {
            enum class Kind { Literal, Static, Theme, Binding };
            Kind kind{ Kind::Literal };
            hstring target, property, text;
            bool setter{};
        };
        std::vector<Change> changes;
        std::function<void(VisualState&, Xaml::Controls::Control const&)> readStoryboard;
        std::function<Object(hstring const&)> resolve;
        using Triggers = winrt::Windows::Foundation::Collections::IVector<Xaml::StateTriggerBase>;
        using Timeline = Xaml::Media::Animation::Storyboard;
        hstring Name() { return name; }
        Timeline Storyboard() { return storyboard.get(); }
        void Storyboard(Timeline const& value) { storyboard.set(value); }
        Xaml::SetterBaseCollection Setters()
        {
            if (!setters.get()) setters.set(make<SetterBaseCollection>());
            return setters.get();
        }
        Triggers StateTriggers()
        {
            if (!triggers.get()) triggers.set(make<mux::runtime::ObjectVector<Xaml::StateTriggerBase>>());
            return triggers.get();
        }
        hstring name;
        mux::runtime::tracker_ref<Timeline> storyboard{ tracking };
        mux::runtime::tracker_ref<Xaml::SetterBaseCollection> setters{ tracking };
        mux::runtime::tracker_ref<Triggers> triggers{ tracking };
    };
}
