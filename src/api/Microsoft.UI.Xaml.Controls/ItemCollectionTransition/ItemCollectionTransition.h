// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemCollectionTransition.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemCollectionTransition : mux::runtime::Tracked<ItemCollectionTransition,
        ItemCollectionTransitionT<ItemCollectionTransition, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Rect = winrt::Windows::Foundation::Rect;
        using OperationKind = Controls::ItemCollectionTransitionOperation;
        using Trigger = Controls::ItemCollectionTransitionTriggers;
        using Provider = Controls::ItemCollectionTransitionProvider;
        ItemCollectionTransition(Provider const& owner, Xaml::UIElement const& value, OperationKind kind,
            Trigger reason, Rect const& from = {}, Rect const& to = {}) :
            provider(owner), operation(kind), triggers(reason), oldBounds(from), newBounds(to)
        {
            element.set(value);
        }
        OperationKind Operation() { return operation; }
        Trigger Triggers() { return triggers; }
        Rect OldBounds() { return oldBounds; }
        Rect NewBounds() { return newBounds; }
        bool HasStarted() { return !!progress.get(); }
        Controls::ItemCollectionTransitionProgress Start();
        Xaml::UIElement Element() { return element.get(); }
        weak_ref<Provider> provider;
    private:
        OperationKind operation;
        Trigger triggers;
        Rect oldBounds, newBounds;
        mux::runtime::tracker_ref<Xaml::UIElement> element{ tracking };
        mux::runtime::tracker_ref<Controls::ItemCollectionTransitionProgress> progress{ tracking };
    };
}
