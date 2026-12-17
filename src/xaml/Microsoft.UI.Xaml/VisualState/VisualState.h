// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml/SetterBaseCollection/SetterBaseCollection.h"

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
        hstring Name();
        Timeline Storyboard();
        void Storyboard(Timeline const& value);
        Xaml::SetterBaseCollection Setters();
        Triggers StateTriggers();
        hstring name;
        mux::runtime::tracker_ref<Timeline> storyboard{ tracking };
        mux::runtime::tracker_ref<Xaml::SetterBaseCollection> setters{ tracking };
        mux::runtime::tracker_ref<Triggers> triggers{ tracking };
    };
}
