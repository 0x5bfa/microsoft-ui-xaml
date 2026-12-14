// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Media/Geometry/GeometryCollections.h"

namespace mux::runtime::geometry
{
    // Geometry resources must be created by the factory of the destination
    // render target. Capture only values, never the projected object graph.
    using Native = winrt::com_ptr<ID2D1Geometry>;
    using Outline = std::function<Native(ID2D1Factory*)>;
    using Point = winrt::Windows::Foundation::Point;
    using Rect = winrt::Windows::Foundation::Rect;

    struct Subscriptions
    {
        Subscriptions() = default;
        explicit Subscriptions(Invalidate invalidate);
        Subscriptions(Subscriptions const&) = delete;
        Subscriptions& operator=(Subscriptions const&) = delete;
        ~Subscriptions();

        void watch(xaml::DependencyObject const&, std::initializer_list<Identifier> keys);
        void watch(xaml::Media::Transform const&);
        void watch(xaml::Media::GradientStopCollection const&);
        void watch(xaml::Media::DoubleCollection const&);
        void watch(xaml::Media::PointCollection const&);

        template<class Implementation, class List>
        void watch_list(List const& list)
        {
            if (callback && list && lists.insert(winrt::get_abi(list)).second)
                winrt::get_self<Implementation>(list)->listeners.watch(callback);
        }

    private:
        struct Entry
        {
            winrt::weak_ref<xaml::DependencyObject> target;
            Property const* key;
            int64_t token;
        };
        std::shared_ptr<Invalidate> callback;
        std::set<void*> lists;
        std::map<std::pair<void*, Property const*>, Entry> entries;
    };

    Outline snapshot(xaml::Media::Geometry const&, Subscriptions&);
    Outline rectangle(Rect, float rx, float ry);
    Outline ellipse(Point center, float rx, float ry);
    Outline line(Point start, Point end);
    Outline polygon(xaml::Media::PointCollection const&, bool closed, xaml::Media::FillRule);
    Outline transformed(Outline, Affine const&);
    ID2D1Factory* measurement_factory();
    Rect bounds_of(Outline const&);
}
