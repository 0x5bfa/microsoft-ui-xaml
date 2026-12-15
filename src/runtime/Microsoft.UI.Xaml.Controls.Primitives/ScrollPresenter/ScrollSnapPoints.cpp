// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/ScrollPresenterTestHooks/ScrollPresenterTestHooks.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using Hooks = UI::Private::Controls::implementation::ScrollPresenterTestHooks;
    namespace
    {
        struct SnapRange
        {
            double start, end, first, last, interval;
            double low{}, high{};
            std::vector<Primitives::SnapPointBase> points;
        };

        // A repeated sequence owns only its declared interval. Adjacent single
        // points meet at the midpoint, or at the boundary of a repeated range.
        std::vector<SnapRange> consolidate(ScrollPresenter& view, int dimension)
        {
            std::vector<SnapRange> ranges;
            auto add = [&]<class Single, class Repeated>(auto const& points, double viewport)
            {
                for (auto const& item : points)
                {
                    if (!item) throw hresult_invalid_argument();
                    double shift{};
                    if constexpr (requires { item.Alignment(); })
                    {
                        auto alignment = item.Alignment();
                        if (alignment == ScrollSnapPointsAlignment::Center) shift = viewport / 2;
                        if (alignment == ScrollSnapPointsAlignment::Far) shift = viewport;
                    }
                    if (auto point = item.template try_as<Single>())
                    {
                        auto value = point.Value() - shift;
                        ranges.push_back({ value, value, value, value, 0 });
                    }
                    else
                    {
                        auto sequence = item.template as<Repeated>();
                        auto start = sequence.Start() - shift;
                        auto end = sequence.End() - shift;
                        auto offset = sequence.Offset() - shift;
                        auto step = sequence.Interval();
                        auto first = offset - std::floor((offset - start) / step) * step;
                        auto last = offset + std::floor((end - offset) / step) * step;
                        ranges.push_back({ start, end, first, last, step });
                    }
                    ranges.back().points.push_back(item);
                }
            };
            if (dimension == 2)
                add.operator()<Primitives::ZoomSnapPoint, Primitives::RepeatedZoomSnapPoint>(view.ZoomSnapPoints(), 0);
            else
                add.operator()<Primitives::ScrollSnapPoint, Primitives::RepeatedScrollSnapPoint>(
                    dimension ? view.VerticalSnapPoints() : view.HorizontalSnapPoints(),
                    dimension ? view.ViewportHeight() : view.ViewportWidth());
            std::stable_sort(ranges.begin(), ranges.end(), [](auto& a, auto& b)
            {
                return a.start == b.start ? a.end < b.end : a.start < b.start;
            });
            std::vector<SnapRange> distinct;
            for (auto& range : ranges)
            {
                if (!distinct.empty() && !range.interval && !distinct.back().interval && distinct.back().start == range.start)
                    distinct.back().points.push_back(range.points.front());
                else distinct.push_back(std::move(range));
            }
            ranges = std::move(distinct);
            for (size_t i = 0; i < ranges.size(); ++i)
            {
                auto& current = ranges[i];
                if (i && ranges[i - 1].end > current.start)
                    throw hresult_invalid_argument(L"Repeated snap point ranges cannot overlap.");
                current.low = current.start;
                current.high = current.end;
                if (current.interval) continue;
                current.low = !i ? -INFINITY : ranges[i - 1].interval ? ranges[i - 1].end :
                    (current.start + ranges[i - 1].end) / 2;
                current.high = i + 1 == ranges.size() ? INFINITY : ranges[i + 1].interval ? ranges[i + 1].start :
                    (current.end + ranges[i + 1].start) / 2;
            }
            return ranges;
        }
    }

    template<class T>
    static auto points_for(Primitives::ScrollPresenter const& view, int dimension)
    {
        auto result = single_threaded_vector<T>();
        if (view)
            for (auto const& range : consolidate(*get_self<ScrollPresenter>(view), dimension))
                result.Append(range.points.front().as<T>());
        return result;
    }

    static SnapRange range_for(Primitives::ScrollPresenter const& view, int dimension, Primitives::SnapPointBase const& point)
    {
        if (view && point)
            for (auto const& range : consolidate(*get_self<ScrollPresenter>(view), dimension))
                for (auto const& item : range.points)
                    if (item == point) return range;
        return {};
    }

    double ScrollPresenter::snapped(double offset, int dimension)
    {
        auto scale = dimension == 2 ? 1. : double(zoom);
        if (!scale) return offset;
        auto target = offset / scale;
        for (auto const& point : consolidate(*this, dimension))
        {
            if (target < point.low || target > point.high) continue;
            auto value = point.first;
            if (point.interval)
                value = std::clamp(value + std::floor((target - value) / point.interval + .5) * point.interval,
                    point.first, point.last);
            return value * scale;
        }
        return offset;
    }

    void ScrollPresenter::configure_snap_points()
    {
        using namespace UI::Composition::Interactions;
        auto compositor = tracker.Compositor();
        auto modifiers = [&](int dimension)
        {
            auto result = single_threaded_vector<InteractionTrackerInertiaModifier>();
            hstring natural = dimension == 2 ? L"T.NaturalRestingScale" :
                dimension ? L"(T.NaturalRestingPosition.Y / T.Scale)" : L"(T.NaturalRestingPosition.X / T.Scale)";
            for (auto const& point : consolidate(*this, dimension))
            {
                auto modifier = InteractionTrackerInertiaRestingValue::Create(compositor);
                auto condition = compositor.CreateExpressionAnimation(natural + L" >= lo && " + natural + L" <= hi");
                condition.SetReferenceParameter(L"T", tracker);
                condition.SetScalarParameter(L"lo", std::isfinite(point.low) ? float(point.low) : -FLT_MAX);
                condition.SetScalarParameter(L"hi", std::isfinite(point.high) ? float(point.high) : FLT_MAX);
                modifier.Condition(condition);
                hstring expression = L"firstPoint";
                if (point.interval)
                    expression = L"Clamp(firstPoint + Floor((" + natural +
                        L" - firstPoint) / stepSize + 0.5) * stepSize, firstPoint, lastPoint)";
                if (dimension != 2) expression = expression + L" * T.Scale";
                auto value = compositor.CreateExpressionAnimation(expression);
                value.SetScalarParameter(L"firstPoint", float(point.first));
                if (dimension != 2 || point.interval) value.SetReferenceParameter(L"T", tracker);
                if (point.interval)
                {
                    value.SetScalarParameter(L"stepSize", float(point.interval));
                    value.SetScalarParameter(L"lastPoint", float(point.last));
                }
                modifier.RestingValue(value);
                result.Append(modifier);
            }
            return result;
        };
        tracker.ConfigurePositionXInertiaModifiers(modifiers(0));
        tracker.ConfigurePositionYInertiaModifiers(modifiers(1));
        tracker.ConfigureScaleInertiaModifiers(modifiers(2));
        snapDirty = false;
    }
}

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    namespace presenter_impl = Xaml::Controls::Primitives::implementation;
    using Hooks = ScrollPresenterTestHooks;
    Hooks::Presenter::ScrollPoints Hooks::GetConsolidatedHorizontalScrollSnapPoints(View const& view)
    {
        return presenter_impl::points_for<ScrollPoint>(view, 0);
    }

    Hooks::Point Hooks::GetHorizontalSnapPointActualApplicableZone(View const& view, ScrollPoint const& point)
    {
        auto range = presenter_impl::range_for(view, 0, point);
        return { float(range.low), float(range.high) };
    }

    int32_t Hooks::GetHorizontalSnapPointCombinationCount(View const& view, ScrollPoint const& point)
    {
        auto range = presenter_impl::range_for(view, 0, point);
        return range.points.empty() ? 0 : int32_t(range.points.size() - 1);
    }

    Hooks::Presenter::ScrollPoints Hooks::GetConsolidatedVerticalScrollSnapPoints(View const& view)
    {
        return presenter_impl::points_for<ScrollPoint>(view, 1);
    }

    Hooks::Point Hooks::GetVerticalSnapPointActualApplicableZone(View const& view, ScrollPoint const& point)
    {
        auto range = presenter_impl::range_for(view, 1, point);
        return { float(range.low), float(range.high) };
    }

    int32_t Hooks::GetVerticalSnapPointCombinationCount(View const& view, ScrollPoint const& point)
    {
        auto range = presenter_impl::range_for(view, 1, point);
        return range.points.empty() ? 0 : int32_t(range.points.size() - 1);
    }

    Hooks::Presenter::ZoomPoints Hooks::GetConsolidatedZoomSnapPoints(View const& view)
    {
        return presenter_impl::points_for<ZoomPoint>(view, 2);
    }

    Hooks::Point Hooks::GetZoomSnapPointActualApplicableZone(View const& view, ZoomPoint const& point)
    {
        auto range = presenter_impl::range_for(view, 2, point);
        return { float(range.low), float(range.high) };
    }

    int32_t Hooks::GetZoomSnapPointCombinationCount(View const& view, ZoomPoint const& point)
    {
        auto range = presenter_impl::range_for(view, 2, point);
        return range.points.empty() ? 0 : int32_t(range.points.size() - 1);
    }
}
