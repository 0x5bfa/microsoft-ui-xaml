// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media/Geometry/Geometry.h"
#include "xaml/Microsoft.UI.Xaml.Media/Geometry/GeometryDrawing.h"
#include "xaml/Microsoft.UI.Xaml.Media/DoubleCollection/DoubleCollection.h"
#include "xaml/Microsoft.UI.Xaml.Media/GeometryCollection/GeometryCollection.h"
#include "xaml/Microsoft.UI.Xaml.Media/GradientStopCollection/GradientStopCollection.h"
#include "xaml/Microsoft.UI.Xaml.Media/PathFigureCollection/PathFigureCollection.h"
#include "xaml/Microsoft.UI.Xaml.Media/PathSegmentCollection/PathSegmentCollection.h"
#include "xaml/Microsoft.UI.Xaml.Media/PointCollection/PointCollection.h"
#include "xaml/Microsoft.UI.Xaml.Media/Transform/Transform.h"
#include "xaml/Microsoft.UI.Xaml.Media/TransformCollection/TransformCollection.h"

#include <variant>

namespace mux::runtime::geometry
{
    using namespace winrt;
    namespace media = xaml::Media;

    Subscriptions::Subscriptions(Invalidate invalidate) :
        callback(std::make_shared<Invalidate>(std::move(invalidate))) {}

    Subscriptions::~Subscriptions()
    {
        callback.reset();
        for (auto const& [id, entry] : entries)
        {
            try
            {
                if (auto target = entry.target.get())
                    target.UnregisterPropertyChangedCallback(property(*entry.key), entry.token);
            }
            catch (hresult_error const&) { /* The tracked object has disconnected. */ }
        }
    }

    void Subscriptions::watch(xaml::DependencyObject const& target, std::initializer_list<Identifier> keys)
    {
        if (!callback || !target) return;
        for (auto const& key : keys)
        {
            auto dp = &descriptor(key);
            auto [entry, inserted] = entries.try_emplace({ get_abi(target), dp }, Entry{ target, dp, 0 });
            if (!inserted) continue;
            entry->second.token = target.RegisterPropertyChangedCallback(key,
                [weak = std::weak_ptr<Invalidate>(callback)](auto const&, auto const&)
                {
                    if (auto invalidate = weak.lock()) (*invalidate)();
                });
        }
    }

    namespace
    {
        // Other media collections have a single TrackedVector hook. Preserve
        // its owner and install just one shared listener list per collection.
        template<class Collection>
        struct CollectionObserver
        {
            using List = typename Collection::List;
            typename Collection::Hook previous;
            Listeners listeners;

            void operator()(List const& before, List const& after)
            {
                if (previous) previous(before, after);
                listeners.notify();
            }

            static void attach(Collection& collection, std::shared_ptr<Invalidate> const& callback)
            {
                auto& hook = collection.changed;
                auto observer = hook.template target<CollectionObserver>();
                if (!observer)
                {
                    hook = CollectionObserver{ hook, {} };
                    observer = hook.template target<CollectionObserver>();
                }
                observer->listeners.watch(callback);
            }
        };

        D2D1_POINT_2F xy(Point value) { return { value.X, value.Y }; }

        D2D1_FILL_MODE mode(media::FillRule rule)
        {
            return rule == media::FillRule::Nonzero ? D2D1_FILL_MODE_WINDING : D2D1_FILL_MODE_ALTERNATE;
        }

        using Segment = std::variant<D2D1_POINT_2F, D2D1_BEZIER_SEGMENT, D2D1_QUADRATIC_BEZIER_SEGMENT, D2D1_ARC_SEGMENT>;

        struct Figure
        {
            D2D1_POINT_2F start;
            bool filled, closed;
            std::vector<Segment> segments;

            void emit(ID2D1GeometrySink* sink) const
            {
                sink->BeginFigure(start, filled ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
                for (auto const& segment : segments)
                {
                    if (auto line = std::get_if<D2D1_POINT_2F>(&segment)) sink->AddLine(*line);
                    else if (auto cubic = std::get_if<D2D1_BEZIER_SEGMENT>(&segment)) sink->AddBezier(cubic);
                    else if (auto quadratic = std::get_if<D2D1_QUADRATIC_BEZIER_SEGMENT>(&segment)) sink->AddQuadraticBezier(quadratic);
                    else sink->AddArc(&std::get<D2D1_ARC_SEGMENT>(segment));
                }
                sink->EndFigure(closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
            }

            void poly(media::PointCollection const& points, uint32_t stride, Subscriptions& changes)
            {
                if (!points) return;
                changes.watch(points);
                auto count = points.Size();
                for (uint32_t i = 0; count - i >= stride; i += stride)
                {
                    auto a = xy(points.GetAt(i));
                    if (stride == 1) segments.emplace_back(a);
                    else if (stride == 2)
                        segments.emplace_back(D2D1_QUADRATIC_BEZIER_SEGMENT{ a, xy(points.GetAt(i + 1)) });
                    else
                        segments.emplace_back(D2D1_BEZIER_SEGMENT{ a, xy(points.GetAt(i + 1)), xy(points.GetAt(i + 2)) });
                }
            }

            void append(media::PathSegment const& value, Subscriptions& changes)
            {
                using namespace media;
                if (auto s = value.try_as<LineSegment>())
                {
                    changes.watch(s, { LineSegment::PointProperty() });
                    segments.emplace_back(xy(s.Point()));
                }
                else if (auto s = value.try_as<BezierSegment>())
                {
                    changes.watch(s, { BezierSegment::Point1Property(), BezierSegment::Point2Property(), BezierSegment::Point3Property() });
                    segments.emplace_back(D2D1_BEZIER_SEGMENT{ xy(s.Point1()), xy(s.Point2()), xy(s.Point3()) });
                }
                else if (auto s = value.try_as<QuadraticBezierSegment>())
                {
                    changes.watch(s, { QuadraticBezierSegment::Point1Property(), QuadraticBezierSegment::Point2Property() });
                    segments.emplace_back(D2D1_QUADRATIC_BEZIER_SEGMENT{ xy(s.Point1()), xy(s.Point2()) });
                }
                else if (auto s = value.try_as<ArcSegment>())
                {
                    changes.watch(s, { ArcSegment::PointProperty(), ArcSegment::SizeProperty(), ArcSegment::RotationAngleProperty(),
                        ArcSegment::SweepDirectionProperty(), ArcSegment::IsLargeArcProperty() });
                    auto size = s.Size();
                    auto end = xy(s.Point());
                    if (size.Width == 0 || size.Height == 0) segments.emplace_back(end);
                    else segments.emplace_back(D2D1::ArcSegment(end, { std::abs(size.Width), std::abs(size.Height) },
                        float(s.RotationAngle()), s.SweepDirection() == SweepDirection::Clockwise ?
                            D2D1_SWEEP_DIRECTION_CLOCKWISE : D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE,
                        s.IsLargeArc() ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
                }
                else if (auto s = value.try_as<PolyLineSegment>())
                {
                    changes.watch(s, { PolyLineSegment::PointsProperty() });
                    poly(s.Points(), 1, changes);
                }
                else if (auto s = value.try_as<PolyQuadraticBezierSegment>())
                {
                    changes.watch(s, { PolyQuadraticBezierSegment::PointsProperty() });
                    poly(s.Points(), 2, changes);
                }
                else if (auto s = value.try_as<PolyBezierSegment>())
                {
                    changes.watch(s, { PolyBezierSegment::PointsProperty() });
                    poly(s.Points(), 3, changes);
                }
                else throw hresult_invalid_argument();
            }
        };

        Outline path(std::vector<Figure> figures, media::FillRule rule)
        {
            if (figures.empty()) return {};
            return [figures = std::move(figures), rule](ID2D1Factory* factory) -> Native
            {
                com_ptr<ID2D1PathGeometry> result;
                check_hresult(factory->CreatePathGeometry(result.put()));
                com_ptr<ID2D1GeometrySink> sink;
                check_hresult(result->Open(sink.put()));
                sink->SetFillMode(mode(rule));
                for (auto const& figure : figures) figure.emit(sink.get());
                check_hresult(sink->Close());
                return result;
            };
        }

        Outline from_path(media::PathGeometry const& value, Subscriptions& changes)
        {
            using namespace media;
            changes.watch(value, { PathGeometry::FillRuleProperty(), PathGeometry::FiguresProperty() });
            auto figures = value.Figures();
            if (!figures) return {};
            changes.watch_list<media::implementation::PathFigureCollection>(figures);
            std::vector<Figure> result;
            for (auto const& figure : figures)
            {
                changes.watch(figure, { PathFigure::StartPointProperty(), PathFigure::IsClosedProperty(),
                    PathFigure::IsFilledProperty(), PathFigure::SegmentsProperty() });
                if (auto segments = figure.Segments())
                {
                    changes.watch_list<media::implementation::PathSegmentCollection>(segments);
                    Figure item{ xy(figure.StartPoint()), figure.IsFilled(), figure.IsClosed() };
                    for (auto const& segment : segments) item.append(segment, changes);
                    if (!item.segments.empty()) result.push_back(std::move(item));
                }
            }
            return path(std::move(result), value.FillRule());
        }

        Outline from_group(media::GeometryGroup const& value, Subscriptions& changes)
        {
            changes.watch(value, { media::GeometryGroup::ChildrenProperty(), media::GeometryGroup::FillRuleProperty() });
            auto list = value.Children();
            if (!list) return {};
            changes.watch_list<media::implementation::GeometryCollection>(list);
            std::vector<Outline> children;
            for (auto const& child : list)
                if (auto content = snapshot(child, changes)) children.push_back(std::move(content));
            if (children.empty()) return {};
            return [children = std::move(children), rule = value.FillRule()](ID2D1Factory* factory) -> Native
            {
                std::vector<Native> owned;
                std::vector<ID2D1Geometry*> sources;
                for (auto const& child : children)
                {
                    owned.push_back(child(factory));
                    sources.push_back(owned.back().get());
                }
                com_ptr<ID2D1GeometryGroup> group;
                check_hresult(factory->CreateGeometryGroup(mode(rule), sources.data(), UINT32(sources.size()), group.put()));
                return group;
            };
        }
    }

    void Subscriptions::watch(media::GradientStopCollection const& stops)
    {
        if (!callback || !stops || !lists.insert(get_abi(stops)).second) return;
        using Stops = media::implementation::GradientStopCollection;
        CollectionObserver<Stops>::attach(*get_self<Stops>(stops), callback);
        for (auto const& stop : stops)
            watch(stop, { media::GradientStop::ColorProperty(), media::GradientStop::OffsetProperty() });
    }

    void Subscriptions::watch(media::Transform const& transform)
    {
        if (!callback || !transform) return;
        if (auto group = transform.try_as<media::TransformGroup>())
        {
            watch(group, { media::TransformGroup::ChildrenProperty() });
            auto children = group.Children();
            if (!children || !lists.insert(get_abi(children)).second) return;
            using Transforms = media::implementation::TransformCollection;
            CollectionObserver<Transforms>::attach(*get_self<Transforms>(children), callback);
            for (auto const& child : children) watch(child);
            return;
        }
        for (auto key : properties)
            if (!key->attached && key->owner.ends_with(L"Transform") && key->applies(transform))
                watch(transform, { property(*key) });
    }

    void Subscriptions::watch(media::DoubleCollection const& list)
    {
        watch_list<media::implementation::DoubleCollection>(list);
    }

    void Subscriptions::watch(media::PointCollection const& list)
    {
        watch_list<media::implementation::PointCollection>(list);
    }

    ID2D1Factory* measurement_factory()
    {
        static auto factory = []
        {
            com_ptr<ID2D1Factory> result;
            check_hresult(D2D1CreateFactory(D2D1_FACTORY_TYPE_MULTI_THREADED, result.put()));
            return result;
        }();
        return factory.get();
    }

    Rect bounds_of(Outline const& outline)
    {
        if (!outline) return {};
        D2D1_RECT_F bounds{};
        check_hresult(outline(measurement_factory())->GetBounds(nullptr, &bounds));
        if (bounds.right < bounds.left || bounds.bottom < bounds.top) return {};
        return { bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top };
    }

    Outline transformed(Outline outline, Affine const& matrix)
    {
        if (!outline || matrix.IsIdentity()) return outline;
        return [outline = std::move(outline), matrix](ID2D1Factory* factory) -> Native
        {
            com_ptr<ID2D1TransformedGeometry> result;
            check_hresult(factory->CreateTransformedGeometry(outline(factory).get(), &matrix, result.put()));
            return result;
        };
    }

    Outline rectangle(Rect r, float rx, float ry)
    {
        auto rect = D2D1::RectF(r.X, r.Y, r.X + std::max(r.Width, 0.f), r.Y + std::max(r.Height, 0.f));
        return [rect, rx, ry](ID2D1Factory* factory) -> Native
        {
            if (rx == 0 || ry == 0)
            {
                com_ptr<ID2D1RectangleGeometry> result;
                check_hresult(factory->CreateRectangleGeometry(rect, result.put()));
                return result;
            }
            com_ptr<ID2D1RoundedRectangleGeometry> result;
            auto rounded = D2D1::RoundedRect(rect, std::min(std::abs(rx), (rect.right - rect.left) / 2),
                std::min(std::abs(ry), (rect.bottom - rect.top) / 2));
            check_hresult(factory->CreateRoundedRectangleGeometry(rounded, result.put()));
            return result;
        };
    }

    Outline ellipse(Point center, float rx, float ry)
    {
        auto oval = D2D1::Ellipse({ center.X, center.Y }, std::abs(rx), std::abs(ry));
        return [oval](ID2D1Factory* factory) -> Native
        {
            com_ptr<ID2D1EllipseGeometry> result;
            check_hresult(factory->CreateEllipseGeometry(oval, result.put()));
            return result;
        };
    }

    Outline snapshot(media::Geometry const& value, Subscriptions& changes)
    {
        using namespace media;
        if (!value) return {};
        changes.watch(value, { Geometry::TransformProperty() });
        Outline outline;
        if (auto geometry = value.try_as<PathGeometry>()) outline = from_path(geometry, changes);
        else if (auto group = value.try_as<GeometryGroup>()) outline = from_group(group, changes);
        else if (auto rect = value.try_as<RectangleGeometry>())
        {
            changes.watch(rect, { RectangleGeometry::RectProperty() });
            outline = rectangle(rect.Rect(), 0, 0);
        }
        else if (auto oval = value.try_as<EllipseGeometry>())
        {
            changes.watch(oval, { EllipseGeometry::CenterProperty(), EllipseGeometry::RadiusXProperty(),
                EllipseGeometry::RadiusYProperty() });
            outline = ellipse(oval.Center(), float(oval.RadiusX()), float(oval.RadiusY()));
        }
        else if (auto segment = value.try_as<LineGeometry>())
        {
            changes.watch(segment, { LineGeometry::StartPointProperty(), LineGeometry::EndPointProperty() });
            outline = line(segment.StartPoint(), segment.EndPoint());
        }
        if (auto transform = value.Transform())
        {
            changes.watch(transform);
            outline = transformed(std::move(outline), get_self<media::implementation::Transform>(transform)->matrix());
        }
        return outline;
    }

    Outline line(Point start, Point end)
    {
        return path({ Figure{ xy(start), false, false, { xy(end) } } }, media::FillRule::EvenOdd);
    }

    Outline polygon(media::PointCollection const& points, bool closed, media::FillRule rule)
    {
        if (!points || points.Size() < 2) return {};
        Figure figure{ xy(points.GetAt(0)), true, closed };
        for (uint32_t i = 1, count = points.Size(); i < count; ++i)
            figure.segments.emplace_back(xy(points.GetAt(i)));
        std::vector<Figure> figures;
        figures.push_back(std::move(figure));
        return path(std::move(figures), rule);
    }
}

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    Geometry::Rect Geometry::Bounds()
    {
        tracking.check_thread();
        mux::runtime::geometry::Subscriptions changes;
        return mux::runtime::geometry::bounds_of(
            mux::runtime::geometry::snapshot(get_strong().as<Media::Geometry>(), changes));
    }

    Media::Geometry Geometry::Empty() { return Media::PathGeometry(); }

    double Geometry::StandardFlatteningTolerance() { return D2D1_DEFAULT_FLATTENING_TOLERANCE; }
}
