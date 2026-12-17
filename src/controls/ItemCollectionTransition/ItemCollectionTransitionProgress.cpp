// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ITEMCOLLECTIONTRANSITIONPROVIDER)
    void ItemCollectionTransitionProgress::Complete()
    {
        if (auto value = Transition())
            if (auto owner = get_self<ItemCollectionTransition>(value)->provider.get())
                get_self<ItemCollectionTransitionProvider>(owner)->notify(value);
    }
#else
#include "Controls.ItemCollectionTransitionProgress.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemCollectionTransitionProgress::ItemCollectionTransitionProgress(Controls::ItemCollectionTransition const& value) : transition(value) {}

    Controls::ItemCollectionTransition ItemCollectionTransitionProgress::Transition() { return transition.get(); }

    Xaml::UIElement ItemCollectionTransitionProgress::Element()
    {
            auto value = Transition();
            return value ? get_self<ItemCollectionTransition>(value)->Element() : nullptr;
        }
}
#endif
