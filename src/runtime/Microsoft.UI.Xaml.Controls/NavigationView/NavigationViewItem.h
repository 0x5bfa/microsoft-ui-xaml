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
        weak_ref<Controls::NavigationView> topOwner;
        bool inTopOverflow{};
        void update_children(bool sourceChanged);
        uint64_t expansionGeneration{};
        mux::runtime::tracker_ref<winrt::Windows::Foundation::Collections::IVector<Object>> menu{ tracking };
    };
}
