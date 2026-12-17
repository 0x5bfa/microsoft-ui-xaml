// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ITEMCOLLECTIONTRANSITIONPROVIDER)
    Controls::ItemCollectionTransitionProgress ItemCollectionTransition::Start()
    {
        if (!progress.get())
            progress.set(make<ItemCollectionTransitionProgress>(get_strong().as<Controls::ItemCollectionTransition>()));
        return progress.get();
    }
#else
#include "Controls.ItemCollectionTransition.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemCollectionTransition::ItemCollectionTransition(Provider const& owner, Xaml::UIElement const& value, OperationKind kind,
            Trigger reason, Rect const& from , Rect const& to ) :
            provider(owner), operation(kind), triggers(reason), oldBounds(from), newBounds(to)
        {
            element.set(value);
        }

    ItemCollectionTransition::OperationKind ItemCollectionTransition::Operation() { return operation; }

    ItemCollectionTransition::Trigger ItemCollectionTransition::Triggers() { return triggers; }

    ItemCollectionTransition::Rect ItemCollectionTransition::OldBounds() { return oldBounds; }

    ItemCollectionTransition::Rect ItemCollectionTransition::NewBounds() { return newBounds; }

    bool ItemCollectionTransition::HasStarted() { return !!progress.get(); }

    Xaml::UIElement ItemCollectionTransition::Element() { return element.get(); }
}
#endif
