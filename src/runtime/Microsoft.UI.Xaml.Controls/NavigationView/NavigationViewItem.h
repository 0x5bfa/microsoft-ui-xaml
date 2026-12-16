// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationViewItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationViewItem : generated::NavigationViewItemT<NavigationViewItem>
    {
        NavigationViewItem();
        Peer OnCreateAutomationPeer() override;
        void update_state(bool transitions) override;
        Object initial(Property const&) override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        static bool has_children(Controls::NavigationViewItem const&);
        Controls::NavigationView navigation_view();
        Controls::NavigationViewItem flyout_parent();
        bool uses_top_child_flyout();
        weak_ref<Controls::NavigationView> topOwner;
        weak_ref<Controls::NavigationView> selectedDescendantOwner;
        uint64_t descendantSelectionGeneration{};
        bool inTopOverflow{};
        void update_children(bool sourceChanged);
        void update_child_flyout(Controls::ItemsRepeater const&);
        void watch_children(Object const& source);
        uint64_t expansionGeneration{};
        mux::runtime::tracker_ref<winrt::Windows::Foundation::Collections::IVector<Object>> menu{ tracking };
        mux::runtime::tracker_ref<Controls::ItemsSourceView> childItems{ tracking };
        Controls::ItemsSourceView::CollectionChanged_revoker childItemsChanged;
        weak_ref<Controls::Primitives::FlyoutBase> childFlyout;
        Controls::Primitives::FlyoutBase::Closed_revoker childFlyoutClosed;
        Xaml::UIElement::PointerReleased_revoker childFlyoutPointer;
        Xaml::UIElement::KeyDown_revoker childFlyoutKey;
    };
}
