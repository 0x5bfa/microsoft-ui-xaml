// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"

#include "VisualStateGroup.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct VisualStateGroup : generated::VisualStateGroupT<VisualStateGroup>
    {
        struct Applied
        {
            weak_ref<Xaml::DependencyObject> target;
            mux::runtime::Property const* property;
            bool deferred;
        };
        std::vector<Applied> applied;
        bool triggered{};
        uint64_t revision{};
        mux::runtime::tracker_ref<Xaml::Media::Animation::Storyboard> running{ tracking };
        event_token completion{};
        void stop();
        using TransitionList = winrt::Windows::Foundation::Collections::IVector<Xaml::VisualTransition>;
        using StateList = winrt::Windows::Foundation::Collections::IVector<Xaml::VisualState>;
        hstring Name();
        TransitionList Transitions();
        StateList States();
        Xaml::VisualState CurrentState();
        hstring name;
        mux::runtime::tracker_ref<TransitionList> transitions{ tracking };
        mux::runtime::tracker_ref<StateList> states{ tracking };
        mux::runtime::tracker_ref<Xaml::VisualState> current{ tracking };
    };
}
