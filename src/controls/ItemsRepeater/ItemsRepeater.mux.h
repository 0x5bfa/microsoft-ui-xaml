// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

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
        void replaced(Property const&, Object const&, Object const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        Visual realize(int32_t, Options);
        void recycle(Visual const&);
    private:
        struct Entry
        {
            explicit Entry(mux::runtime::Lifetime& owner) : element(owner), factory(owner) {}
            mux::runtime::tracker_ref<Visual> element;
            mux::runtime::tracker_ref<Xaml::IElementFactory> factory;
            int32_t index{};
            bool requested{}, pinned{};
        };
        std::vector<std::unique_ptr<Entry>> entries;
        mux::runtime::tracker_ref<Controls::ItemsSourceView> source{ tracking };
        mux::runtime::tracker_ref<Controls::LayoutContext> context{ tracking };
        mux::runtime::tracker_ref<Controls::Layout> active{ tracking };
        event_token collectionToken{}, measureToken{}, arrangeToken{};
        void change_layout(Controls::Layout const&);
        void collection_changed(Interop::NotifyCollectionChangedEventArgs const&);
        void clear();
        void disconnect_layout();
    };
}
