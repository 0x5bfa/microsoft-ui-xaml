// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemCollectionTransitionCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemCollectionTransitionCompletedEventArgs::ItemCollectionTransitionCompletedEventArgs(Controls::ItemCollectionTransition const& value)
    {
            transition.set(value);
        }

    Controls::ItemCollectionTransition ItemCollectionTransitionCompletedEventArgs::Transition() { return transition.get(); }

    Xaml::UIElement ItemCollectionTransitionCompletedEventArgs::Element() { return get_self<ItemCollectionTransition>(Transition())->Element(); }
}
