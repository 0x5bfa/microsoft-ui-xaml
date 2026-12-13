// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.Selector.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct Selector : generated::SelectorT<Selector>
    {
        using Indices = std::vector<int32_t>;
        using Values = std::vector<Object>;
        using Action = winrt::Windows::Foundation::Collections::CollectionChange;
        ~Selector();
        static int32_t DefaultSelectedIndex() { return -1; }
        static bool GetIsSelectionActive(Xaml::DependencyObject const&);
        Peer OnCreateAutomationPeer() override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void PrepareContainerForItemOverride(Container const&, Object const&) override;
        void ClearContainerForItemOverride(Container const&, Object const&) override;
        void items_changed(Change const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;

        virtual bool multiple() { return false; }
        virtual void activate(int32_t, bool pointer);
        virtual bool highlighted(int32_t, bool isSelected) { return isSelected; }
        int32_t index_of(Object const&);
        bool selected(int32_t) const;
        Indices const& selected_indices() const { return indices; }
        void set_selected(int32_t index, bool value);
        void select_only(int32_t index);
        void scroll_to(int32_t index);
        int32_t navigate(mux::runtime::Key, int32_t current);
        void notify_automation(Controls::SelectionChangedEventArgs const&);

    protected:
        virtual bool allow_custom() { return false; }
        virtual void selection_changed(int32_t previous, int32_t current);
        virtual void selection_active(bool);
        void apply_selection(Indices next, Object const& custom = nullptr, bool preserveValue = false);
        void synchronize_current();
        Controls::ItemCollection selected_items();
        void refresh_containers();
        void focus_item(int32_t, Xaml::FocusState);
        bool selectable(int32_t);
        int32_t focusedIndex{ -1 };
        bool changing{};
        bool active{};

    private:
        void reconcile(Action, int32_t);
        void watch_view();
        bool synchronized();
        void follow_current();
        int32_t find_value(Object const&);
        void edit_selection(Values const&);
        void write_selection(Values const&);
        void mark(int32_t, Object const&, bool);
        Indices indices;
        std::vector<std::unique_ptr<mux::runtime::tracker_ref<Object>>> selection;
        mux::runtime::tracker_ref<Controls::ItemCollection> publicSelection{ tracking };
        mux::runtime::tracker_ref<Object> pendingItem{ tracking };
        mux::runtime::tracker_ref<Data::ICollectionView> monitored{ tracking };
        event_token currentToken{};
        int32_t pendingIndex{ -1 };
        bool replacingSource{};
        bool writingList{};
        bool refreshSelection{};
    };
}
