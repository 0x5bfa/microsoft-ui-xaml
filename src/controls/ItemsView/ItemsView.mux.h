// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsView.mux.g.h"
#include <deque>
#include <winrt/Microsoft.UI.Xaml.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsView : generated::ItemsViewT<ItemsView>
    {
        using Mode = Controls::ItemsViewSelectionMode;
        using Trigger = Controls::ItemContainerInteractionTrigger;
        using Item = Controls::ItemContainer;
        using Repeater = Controls::ItemsRepeater;
        using Model = Controls::SelectionModel;
        using Scroll = Controls::ScrollView;
        using Point = winrt::Windows::Foundation::Point;
        using Key = winrt::Windows::System::VirtualKey;
        using Controller = Primitives::IScrollController;
        using View = winrt::Windows::Foundation::Collections::IVectorView<Object>;
        ItemsView();
        ~ItemsView();
        static constexpr int32_t DefaultCurrentItemIndex() { return -1; }
        static constexpr Mode DefaultSelectionMode() { return Mode::Single; }
        View SelectedItems() { return model().SelectedItems(); }
        void Select(int32_t index) { model().Select(index); }
        void Deselect(int32_t index) { model().Deselect(index); }
        bool IsSelected(int32_t);
        void SelectAll() { model().SelectAllFlat(); }
        void DeselectAll() { model().ClearSelection(); }
        void InvertSelection();
        bool TryGetItemIndex(double, double, int32_t&);
        void StartBringItemIntoView(int32_t, Xaml::BringIntoViewOptions const&);
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        Xaml::Thickness inset() override { return {}; }
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool) override;
        Size ArrangeOverride(Size const&) override;
        Model model() { return selection.get(); }
        Repeater repeater() { return items.get(); }
        Point reference() const { return navigationPoint; }
    private:
        struct Subscription
        {
            weak_ref<Item> item;
            Item::ItemInvoked_revoker invoked;
            Visual::GettingFocus_revoker focus;
            Visual::KeyDown_revoker key;
            int64_t selected{};
            ~Subscription();
        };
        void detach();
        void set_source();
        void bind_source();
        void ensure_template();
        void source_changed();
        void configure(Item const&, bool clear = false);
        void prepare_item(Visual const&, int32_t);
        void clear_item(Visual const&);
        void selected_changed(Item const&);
        void selection_changed();
        void sync_selection();
        void deselect_preserving_anchor(int32_t);
        void invoke_item(Item const&, Controls::ItemContainerInvokedEventArgs const&);
        void interact(int32_t, Trigger, bool focus);
        void getting_focus(Visual const&, Input::GettingFocusEventArgs const&);
        void update_reference(bool force = false);
        void navigate(Input::KeyRoutedEventArgs const&);
        bool move_focus(Key);
        bool drain_keys();
        int32_t neighbor(Key, int32_t);
        int32_t nearest(double, double, bool, bool = false, bool = false);
        Rect item_bounds(Visual const&);
        void apply_controller();
        void finish_bring();
        void retain_anchor();
        void bring(int32_t, Xaml::BringIntoViewOptions const&, bool);
        int32_t count();
        mux::runtime::tracker_ref<Model> selection{ tracking }, current{ tracking };
        mux::runtime::tracker_ref<Controls::ItemsSourceView> sourceView{ tracking };
        mux::runtime::tracker_ref<Controller> savedController{ tracking };
        mux::runtime::tracker_ref<Xaml::IElementFactory> implicitTemplate{ tracking };
        weak_ref<Repeater> items;
        weak_ref<Visual> bringTarget;
        std::map<void*, std::unique_ptr<Subscription>> subscriptions;
        std::shared_ptr<void> sourceSubscription;
        Controls::ItemsSourceView::CollectionChanged_revoker collection;
        Repeater::ElementPrepared_revoker prepared;
        Repeater::ElementClearing_revoker clearing;
        Repeater::ElementIndexChanged_revoker shifted;
        Scroll::AnchorRequested_revoker anchor;
        Scroll::ScrollCompleted_revoker completed;
        Scroll::BringingIntoView_revoker bringing;
        Controls::ScrollingScrollBarVisibility savedVisibility{};
        Point navigationPoint{ -1, -1 };
        int32_t referenceIndex{ -1 }, scrollId{ -1 };
        std::deque<Key> keys;
        double anchorX{}, anchorY{};
        event_token rendering{};
        int frames{};
        uint64_t requestGeneration{};
        bool interacting{}, pendingSelection{}, saved{}, scrolling{}, navigating{}, changingTemplate{};
    };
}
