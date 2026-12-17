// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransition.h"
#include "Controls.ItemCollectionTransitionProgress.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemCollectionTransitionProgress : ItemCollectionTransitionProgressT<ItemCollectionTransitionProgress>
    {
        explicit ItemCollectionTransitionProgress(Controls::ItemCollectionTransition const& value);
        Controls::ItemCollectionTransition Transition();
        Xaml::UIElement Element();
        void Complete();
    private:
        weak_ref<Controls::ItemCollectionTransition> transition;
    };
}
