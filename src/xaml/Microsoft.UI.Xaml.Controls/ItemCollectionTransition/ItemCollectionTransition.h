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
            Trigger reason, Rect const& from = {}, Rect const& to = {});
        OperationKind Operation();
        Trigger Triggers();
        Rect OldBounds();
        Rect NewBounds();
        bool HasStarted();
        Controls::ItemCollectionTransitionProgress Start();
        Xaml::UIElement Element();
        weak_ref<Provider> provider;
    private:
        OperationKind operation;
        Trigger triggers;
        Rect oldBounds, newBounds;
        mux::runtime::tracker_ref<Xaml::UIElement> element{ tracking };
        mux::runtime::tracker_ref<Controls::ItemCollectionTransitionProgress> progress{ tracking };
    };
}
