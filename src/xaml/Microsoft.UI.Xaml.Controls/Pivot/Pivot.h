// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Pivot.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Pivot : generated::PivotT<Pivot>
    {
        Peer OnCreateAutomationPeer() override;
        static bool DefaultIsHeaderItemsCarouselEnabled() { return true; }
        static int32_t DefaultSelectedIndex() { return -1; }
        bool IsItemItsOwnContainerOverride(Object const& item) override { return !!item.try_as<Controls::PivotItem>(); }
        Container GetContainerForItemOverride() override { return Controls::PivotItem{}; }
        void replaced(Property const&, Object const&, Object const&) override;
        Visual default_content() override;
        void refresh_items() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void update_headers();
    private:
        void select(int32_t index);
        void display(Controls::PivotItem const&);
        int32_t index_of(Object const&);
        void notify(std::wstring_view name, Controls::PivotItem const&);
        weak_ref<Controls::PivotItem> active;
        weak_ref<Primitives::PivotHeaderPanel> headers;
        weak_ref<Controls::ContentPresenter> title;
        mux::runtime::tracker_ref<Object> current{ tracking };
        bool selecting{};
        std::optional<int32_t> pendingIndex;
    };
}
