// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.VirtualizingLayoutContext.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct VirtualizingLayoutContext : generated::VirtualizingLayoutContextT<VirtualizingLayoutContext>
    {
        using Rect = winrt::Windows::Foundation::Rect;
        using Point = winrt::Windows::Foundation::Point;
        using Options = Controls::ElementRealizationOptions;
        int32_t ItemCount();
        Object GetItemAt(int32_t index);
        Rect RealizationRect();
        Rect VisibleRect();
        Xaml::UIElement GetOrCreateElementAt(int32_t index, Options options = Options::None);
        void RecycleElement(Xaml::UIElement const& value);
        int32_t RecommendedAnchorIndex();
        Point LayoutOrigin();
        void LayoutOrigin(Point const& value);
        virtual int32_t ItemCountCore();
        virtual Object GetItemAtCore(int32_t index);
        virtual Rect RealizationRectCore();
        virtual Rect VisibleRectCore();
        virtual Xaml::UIElement GetOrCreateElementAtCore(int32_t index, Options options);
        virtual void RecycleElementCore(Xaml::UIElement const& value);
        virtual int32_t RecommendedAnchorIndexCore();
        virtual Point LayoutOriginCore();
        virtual void LayoutOriginCore(Point const& value);
        Rect realization{ 0, 0, INFINITY, INFINITY }, viewport{ 0, 0, INFINITY, INFINITY };
        Point origin{};
        int32_t anchor{ -1 };
        // Built-in layouts keep their measurements on the host context so a shared
        // layout can measure a second repeater before arranging the first one.
        struct Measurements
        {
            int32_t first{}, end{}, columns{ 1 };
            float start{}, average{}, width{}, height{};
        } measured;
    };
}
