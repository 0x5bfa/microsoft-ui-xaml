// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ListBox.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListBox : generated::ListBoxT<ListBox>
    {
        using Vector = winrt::Windows::Foundation::Collections::IVector<Object>;
        static bool DefaultSingleSelectionFollowsFocus() { return true; }
        Vector SelectedItems() { return selected_items().as<Vector>(); }
        void SelectAll();
        void ScrollIntoView(Object const&);
        bool multiple() override { return SelectionMode() != Controls::SelectionMode::Single; }
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        bool IsItemItsOwnContainerOverride(Object const& item) override { return !!item.try_as<Controls::ListBoxItem>(); }
        Container GetContainerForItemOverride() override { return Controls::ListBoxItem{}; }
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        void selection_changed(int32_t, int32_t) override;
        void items_changed(Change const&) override;
        void activate(int32_t, bool) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        Size ArrangeOverride(Size const&) override;
    private:
        void select_range(int32_t, int32_t, bool);
        int32_t anchor{ -1 };
        int32_t pendingScroll{ -1 };
    };
}
