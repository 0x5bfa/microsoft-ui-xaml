// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <map>

#include "Controls.ItemsRepeater.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsRepeater : generated::ItemsRepeaterT<ItemsRepeater>
    {
        using Options = Controls::ElementRealizationOptions;
        ItemsRepeater();
        ~ItemsRepeater();
        static double DefaultHorizontalCacheLength() { return 2; }
        static double DefaultVerticalCacheLength() { return 2; }
        int32_t GetElementIndex(Visual const&);
        Visual TryGetElement(int32_t);
        Visual GetOrCreateElement(int32_t);
        Controls::ItemsSourceView ItemsSourceView() { return source.get(); }
        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::RepeaterAutomationPeer(self().as<Controls::ItemsRepeater>());
        }
        Visuals children() override;
        void changing_root(bool) override;
        void OnBringIntoViewRequested(Xaml::BringIntoViewRequestedEventArgs const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        Visual realize(int32_t, Options);
        void recycle(Visual const&);
    private:
        struct Binding
        {
            explicit Binding(mux::runtime::Lifetime& owner) : data(owner), component(owner) {}
            mux::runtime::tracker_ref<Object> data;
            mux::runtime::tracker_ref<Markup::IDataTemplateComponent> component;
            int32_t phase{};
        };
        void bind_template(Visual const&, Object const&, int32_t index);
        void schedule_phase();
        bool process_phase();
        bool phasePending{};
        struct Entry
        {
            explicit Entry(mux::runtime::Lifetime& owner) : element(owner), factory(owner) {}
            mux::runtime::tracker_ref<Visual> element;
            mux::runtime::tracker_ref<Xaml::IElementFactory> factory;
            int32_t index{};
            std::optional<hstring> key;
            bool requested{}, pinned{}, registered{}, prepared{};
            std::optional<Rect> slot;
            std::unique_ptr<Binding> binding;
            weak_ref<Controls::ItemCollectionTransition> removal;
        };
        std::vector<std::unique_ptr<Entry>> entries;
        std::map<std::wstring, std::unique_ptr<Entry>, std::less<>> resetPool;
        void insert_entry(std::unique_ptr<Entry>);
        void retain_keyed_elements();
        void discard_reset_elements();
        mux::runtime::tracker_ref<Controls::ItemsSourceView> source{ tracking };
        mux::runtime::tracker_ref<Controls::LayoutContext> context{ tracking };
        mux::runtime::tracker_ref<Controls::Layout> active{ tracking };
        event_token collectionToken{}, measureToken{}, arrangeToken{};
        using Provider = Controls::ItemCollectionTransitionProvider;
        using Trigger = Controls::ItemCollectionTransitionTriggers;
        using Operation = Controls::ItemCollectionTransitionOperation;
        mux::runtime::tracker_ref<Provider> transitions{ tracking };
        Provider::TransitionCompleted_revoker completed;
        std::vector<std::unique_ptr<Entry>> removing;
        Trigger changes{};
        bool explicitProvider{}, switchingLayout{};
        void set_provider(Provider const&);
        void queue_transitions();
        void finish_removal(Controls::ItemCollectionTransition const&);
        void recycle_entry(std::unique_ptr<Entry>);
        void release_element(std::unique_ptr<Entry>);
        struct Scroller
        {
            weak_ref<Visual> owner;
            Controls::ScrollViewer::ViewChanged_revoker viewer;
            Primitives::ScrollPresenter::ViewChanged_revoker presenter;
            Xaml::FrameworkElement::SizeChanged_revoker size;
        };
        std::vector<Scroller> scrollers;
        weak_ref<Visual> madeAnchor, bringTarget;
        Media::CompositionTarget::Rendering_revoker anchorRendering;
        void register_candidates();
        void release_anchor_on_render();
        bool outside{}, cachePending{};
        Size cache{};
        void disconnect_scrollers();
        void update_viewport(Controls::VirtualizingLayoutContext const&);
        void after_arrange(Size);
        Controls::IScrollAnchorProvider anchor_provider();
        void change_layout(Controls::Layout const&);
        void collection_changed(Interop::NotifyCollectionChangedEventArgs const&, bool sourceChanged = false);
        void clear();
        void disconnect_layout();
    };
}
