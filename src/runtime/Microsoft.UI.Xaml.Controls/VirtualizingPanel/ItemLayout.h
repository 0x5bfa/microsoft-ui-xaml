// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/Panel/Panel.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // The two Items panels derive directly from Panel in the WinRT contract.
    // Share their realization policy with VirtualizingPanel through composition.
    struct ItemLayout
    {
        using Visual = Panel::Visual;
        using Visuals = Panel::Visuals;
        using Size = Panel::Size;
        using Rect = Panel::Rect;
        using Object = Panel::Object;
        using Direction = Controls::PanelScrollingDirection;
        using Mode = Controls::ItemsUpdatingScrollMode;

        struct Options
        {
            bool vertical{ true }, wrap{}, sticky{}, recycle{ true }, requiresScroll{};
            Size cell{ NAN, NAN };
            int32_t maximum{ -1 }, selected{ -1 };
            bool loop{};
            float cache{}, buffer{};
            Xaml::Thickness padding{};
            Primitives::GroupHeaderPlacement placement{ Primitives::GroupHeaderPlacement::Top };
            Mode updating{ Mode::KeepItemsInView };
            Xaml::HorizontalAlignment horizontal{ Xaml::HorizontalAlignment::Left };
            Xaml::VerticalAlignment verticalAlignment{ Xaml::VerticalAlignment::Top };
            std::function<bool(Object const&, Visual const&)> cancelCleanup;
        };

        struct Slot
        {
            weak_ref<Visual> element;
            int32_t index;
            Rect rect;
            float groupEnd{};
            bool sticky{};
        };

        explicit ItemLayout(mux::runtime::Lifetime& lifetime) : anchor(lifetime) {}
        ~ItemLayout();
        static Controls::ItemsControl owner_of(Panel&);
        Size measure(Panel&, Size, Options const&);
        Size arrange(Size);
        void set_offset(Panel&, bool horizontal, double);
        void bring(int32_t index);
        Visuals paint_order(Visuals) const;

        int32_t firstVisible{ -1 }, lastVisible{ -1 }, firstCache{ -1 }, lastCache{ -1 };
        int32_t count{}, perLine{ 1 };
        Direction direction{};
        Size extent{}, viewport{};
        float x{}, y{}, interval{}, period{};
        int32_t loopIndex{};
        bool offsetPending{};
        bool vertical{ true }, wrapping{}, virtualizing{};
        bool canHorizontal{}, canVertical{}, external{};
        weak_ref<Controls::ScrollViewer> viewer;
        std::vector<Slot> slots;

    private:
        void watch(Controls::ItemCollection const&, Panel&);
        void reset_sizes();
        std::vector<weak_ref<Visual>> retained;
        std::map<int32_t, Size> sizes;
        mux::runtime::tracker_ref<Object> anchor;
        weak_ref<Controls::ItemCollection> observed;
        event_token changedToken{};
        int32_t requested{ -1 };
        float estimate{}, anchorDelta{}, localStart{}, trailing{};
        bool changed{}, initialized{};
        Size previousLimit{};
        Xaml::HorizontalAlignment horizontalAlignment{};
        Xaml::VerticalAlignment verticalAlignment{};
    };
}
