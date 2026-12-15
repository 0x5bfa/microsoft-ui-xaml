// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransition.mux.h"
#include "Controls.ItemCollectionTransitionProgress.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemCollectionTransitionProgress : ItemCollectionTransitionProgressT<ItemCollectionTransitionProgress>
    {
        explicit ItemCollectionTransitionProgress(Controls::ItemCollectionTransition const& value) : transition(value) {}
        Controls::ItemCollectionTransition Transition() { return transition.get(); }
        Xaml::UIElement Element()
        {
            auto value = Transition();
            return value ? get_self<ItemCollectionTransition>(value)->Element() : nullptr;
        }
        void Complete();
    private:
        weak_ref<Controls::ItemCollectionTransition> transition;
    };
}
