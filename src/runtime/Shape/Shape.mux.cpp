// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Shape/Shape.mux.h"
#include "runtime/Transform/Transform.mux.h"

#include <cfloat>

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    namespace geometry = mux::runtime::geometry;
    namespace composition = winrt::Microsoft::UI::Composition;
    using mux::runtime::Affine;
    using StretchMode = Media::Stretch;

    namespace
    {
        struct Pen
        {
            float width{};
            D2D1_STROKE_STYLE_PROPERTIES style{};
            std::vector<float> dashes;

            com_ptr<ID2D1StrokeStyle> create(ID2D1Factory* factory) const
            {
                com_ptr<ID2D1StrokeStyle> result;
                check_hresult(factory->CreateStrokeStyle(&style, dashes.empty() ? nullptr : dashes.data(),
                    UINT32(dashes.size()), result.put()));
                return result;
            }
        };

        float stroke_width(Shape& shape)
        {
            return shape.Stroke() ? std::abs(float(shape.StrokeThickness())) : 0.f;
        }

        // Match CShape::ApplyContentStretch. An unconstrained dimension
        // tracks the constrained one only for the two uniform modes.
        std::pair<float, float> scales(Shape::Size size, Shape::Rect natural, float stroke, StretchMode mode)
        {
            bool boundedX = std::isfinite(size.Width), boundedY = std::isfinite(size.Height);
            float x = 1, y = 1;
            if (boundedX && natural.Width > FLT_EPSILON) x = std::max(0.f, size.Width - stroke) / natural.Width;
            if (boundedY && natural.Height > FLT_EPSILON) y = std::max(0.f, size.Height - stroke) / natural.Height;
            if (mode == StretchMode::Uniform || mode == StretchMode::UniformToFill)
            {
                if (!boundedX) x = y;
                else if (!boundedY) y = x;
                else x = y = mode == StretchMode::Uniform ? std::min(x, y) : std::max(x, y);
            }
            return { x, y };
        }

        void watch_brush(Shape::Subscriptions& changes, Media::Brush const& brush)
        {
            // UIElement already observes solid color, opacity and fallback color.
            if (auto gradient = brush.try_as<Media::LinearGradientBrush>())
            {
                changes.watch(gradient, { Media::Brush::TransformProperty(), Media::Brush::RelativeTransformProperty(),
                    Media::GradientBrush::GradientStopsProperty(), Media::GradientBrush::MappingModeProperty(),
                    Media::GradientBrush::SpreadMethodProperty(), Media::LinearGradientBrush::StartPointProperty(),
                    Media::LinearGradientBrush::EndPointProperty() });
                changes.watch(gradient.Transform());
                changes.watch(gradient.RelativeTransform());
                if (auto stops = gradient.GradientStops())
                    for (auto const& stop : stops)
                        changes.watch(stop, { Media::GradientStop::ColorProperty(), Media::GradientStop::OffsetProperty() });
            }
        }
    }

    // This is also the complete state captured by Surface::Fill::draw.
    // Keep subscriptions and projected brushes on the shape, outside it.
    struct Shape::Drawing
    {
        Outline outline;
        Rect natural{};
        Size size{};
        Pen pen;

        geometry::Native realize(ID2D1Factory* factory, Affine const& matrix) const
        {
            auto value = outline(factory);
            if (matrix.IsIdentity()) return value;
            com_ptr<ID2D1TransformedGeometry> result;
            check_hresult(factory->CreateTransformedGeometry(value.get(), &matrix, result.put()));
            return result;
        }

        Size measure(Size available, StretchMode mode) const
        {
            if (!outline) return {};
            if (mode == StretchMode::None)
                return { std::max(0.f, natural.X + natural.Width + pen.width / 2),
                    std::max(0.f, natural.Y + natural.Height + pen.width / 2) };
            auto [x, y] = scales(available, natural, pen.width, mode);
            return { natural.Width * x + pen.width, natural.Height * y + pen.width };
        }
    };

    Shape::Object Shape::initial(Property const& key)
    {
        if (&key == &StretchDescriptor)
            return box_value(uses_layout_size() ? StretchMode::Fill : StretchMode::None);
        if (&key == &StrokeDashArrayDescriptor)
        {
            if (!dashes.get()) dashes.set(Media::DoubleCollection());
            return dashes.get();
        }
        return FrameworkElement::initial(key);
    }

    void Shape::changed(Property const& key)
    {
        cached.reset();
        subscriptions.reset();
        FrameworkElement::changed(key);
    }

    Shape::Drawing const& Shape::drawing(Size size)
    {
        if (cached && (!uses_layout_size() || cached->size == size)) return *cached;

        auto changes = std::make_unique<Subscriptions>([weak = get_weak()]
        {
            if (auto shape = weak.get())
            {
                shape->cached.reset();
                shape->subscriptions.reset();
                shape->InvalidateMeasure();
            }
        });
        auto next = std::make_shared<Drawing>();
        next->size = size;
        next->outline = outline(size, *changes);
        next->natural = geometry::bounds_of(next->outline);
        watch_brush(*changes, Fill());
        watch_brush(*changes, Stroke());

        auto& pen = next->pen;
        pen.width = stroke_width(*this);
        if (pen.width > 0)
        {
            if (auto array = StrokeDashArray())
            {
                changes->watch(array);
                for (auto value : array) pen.dashes.push_back(float(value));
            }
            pen.style = D2D1::StrokeStyleProperties(
                static_cast<D2D1_CAP_STYLE>(StrokeStartLineCap()), static_cast<D2D1_CAP_STYLE>(StrokeEndLineCap()),
                static_cast<D2D1_CAP_STYLE>(StrokeDashCap()), static_cast<D2D1_LINE_JOIN>(StrokeLineJoin()),
                float(StrokeMiterLimit()), pen.dashes.empty() ? D2D1_DASH_STYLE_SOLID : D2D1_DASH_STYLE_CUSTOM,
                float(StrokeDashOffset()));
        }
        subscriptions = std::move(changes);
        cached = std::move(next);
        return *cached;
    }

    Shape::Size Shape::MeasureOverride(Size const& available)
    {
        auto mode = Stretch();
        if (!uses_layout_size()) return drawing(available).measure(available, mode);
        if (mode == StretchMode::UniformToFill)
        {
            auto edge = std::max(available.Width, available.Height);
            if (!std::isfinite(edge)) edge = std::min(available.Width, available.Height);
            if (std::isfinite(edge)) return { edge, edge };
        }
        return { std::isnan(Width()) ? 0.f : float(Width()), std::isnan(Height()) ? 0.f : float(Height()) };
    }

    Shape::Size Shape::ArrangeOverride(Size const& size)
    {
        if (uses_layout_size() || Stretch() == StretchMode::None) return size;
        return drawing(size).measure(size, Stretch());
    }

    Shape::Rect Shape::outline_rect(Size size, bool rectangle)
    {
        float stroke = stroke_width(*this);
        if (rectangle && (stroke >= size.Width || stroke >= size.Height)) stroke = 0;
        auto width = std::max(0.f, size.Width - stroke);
        auto height = std::max(0.f, size.Height - stroke);
        switch (Stretch())
        {
        case StretchMode::Uniform: width = height = std::min(width, height); break;
        case StretchMode::UniformToFill: width = height = std::max(width, height); break;
        case StretchMode::None: width = height = 0; break;
        case StretchMode::Fill: break;
        }
        return { stroke / 2, stroke / 2, width, height };
    }

    Affine Shape::stretch_matrix(Size size, Drawing const& value)
    {
        auto mode = Stretch();
        if (uses_layout_size() || mode == StretchMode::None || !value.outline) return Affine::Identity();
        auto r = value.natural;
        auto stroke = value.pen.width;
        float width = size.Width - stroke, height = size.Height - stroke;
        if (width <= 0) width = stroke;
        if (height <= 0) height = stroke;
        if (width <= 0 || height <= 0) return Affine::Identity();

        // A horizontal or vertical line still needs a finite transform.
        float sx = width / (r.Width > 0 ? r.Width : 1.f);
        float sy = height / (r.Height > 0 ? r.Height : 1.f);
        float x = stroke / 2, y = stroke / 2;
        if (mode == StretchMode::Uniform)
        {
            sx = sy = std::min(sx, sy);
            x += (width - (r.Width > 0 ? r.Width : 1.f) * sx) / 2;
            y += (height - (r.Height > 0 ? r.Height : 1.f) * sy) / 2;
        }
        else if (mode == StretchMode::UniformToFill) sx = sy = std::max(sx, sy);
        return Affine::Translation(-r.X, -r.Y) * Affine::Scale(sx, sy) * Affine::Translation(x, y);
    }

    Media::Transform Shape::GeometryTransform()
    {
        tracking.check_thread();
        auto size = RenderSize();
        if (size == Size{} && std::isfinite(Width()) && std::isfinite(Height()))
            size = { float(Width()), float(Height()) };
        return Media::implementation::Transform::project(stretch_matrix(size, drawing(size)));
    }

    bool Shape::contains(float x, float y)
    {
        auto size = RenderSize();
        if (Stretch() == StretchMode::UniformToFill && (x < 0 || y < 0 || x >= size.Width || y >= size.Height))
            return false;
        auto const& value = drawing(size);
        if (!value.outline) return false;
        auto factory = geometry::measurement_factory();
        auto native = value.realize(factory, stretch_matrix(size, value));
        BOOL hit{};
        if (Fill()) check_hresult(native->FillContainsPoint({ x, y }, nullptr, &hit));
        if (!hit && value.pen.width > 0)
            check_hresult(native->StrokeContainsPoint({ x, y }, value.pen.width,
                value.pen.create(factory).get(), nullptr, &hit));
        return hit != FALSE;
    }

    void Shape::render(Surface& surface, Rect const& rect, double opacity)
    {
        if (rect.Width <= 0 || rect.Height <= 0) return;
        Size size{ rect.Width, rect.Height };
        auto const& value = drawing(size);
        if (!value.outline || (!Fill() && !Stroke())) return;
        auto matrix = stretch_matrix(size, value);
        auto factory = geometry::measurement_factory();
        auto native = value.realize(factory, matrix);
        bool clip = Stretch() == StretchMode::UniformToFill;

        // Give each brush its own destination bounds, including caps, joins
        // and dash extents for the stroke. Surface maps gradients to this box.
        auto submit = [&](Media::Brush const& brush, bool stroke)
        {
            if (!brush || (stroke && value.pen.width <= 0)) return;
            D2D1_RECT_F area{};
            if (stroke)
                check_hresult(native->GetWidenedBounds(value.pen.width, value.pen.create(factory).get(), nullptr, &area));
            else
                check_hresult(native->GetBounds(nullptr, &area));
            if (area.right <= area.left || area.bottom <= area.top) return;

            Surface::Fill fill{ { rect.X + area.left, rect.Y + area.top, area.right - area.left, area.bottom - area.top } };
            auto local = matrix * Affine::Translation(-area.left, -area.top);
            fill.draw = [data = cached, local, area, size, stroke, clip](ID2D1RenderTarget* target, ID2D1Brush* paint)
            {
                com_ptr<ID2D1Factory> destination;
                target->GetFactory(destination.put());
                auto path = data->realize(destination.get(), local);
                com_ptr<ID2D1StrokeStyle> style;
                if (stroke) style = data->pen.create(destination.get());
                auto previous = target->GetAntialiasMode();
                target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                if (clip)
                    target->PushAxisAlignedClip(D2D1::RectF(-area.left, -area.top,
                        size.Width - area.left, size.Height - area.top), D2D1_ANTIALIAS_MODE_ALIASED);
                if (stroke) target->DrawGeometry(path.get(), paint, data->pen.width, style.get());
                else target->FillGeometry(path.get(), paint);
                if (clip) target->PopAxisAlignedClip();
                target->SetAntialiasMode(previous);
            };
            surface.shape(std::move(fill), brush, opacity);
        };
        submit(Fill(), false);
        submit(Stroke(), true);
    }

    struct Shape::Mask
    {
        explicit Mask(composition::Compositor const& compositor)
        {
            frame.container = compositor.CreateContainerVisual();
            source = compositor.CreateVisualSurface();
            source.SourceVisual(frame.container);
            auto alpha = compositor.CreateSurfaceBrush(source);
            alpha.Stretch(composition::CompositionStretch::Fill);
            brush = compositor.CreateMaskBrush();
            brush.Source(compositor.CreateColorBrush({ 255, 255, 255, 255 }));
            brush.Mask(alpha);
        }

        Surface frame;
        composition::CompositionVisualSurface source{ nullptr };
        composition::CompositionMaskBrush brush{ nullptr };
    };

    void Shape::update_mask()
    {
        // Draw into an independent visual so using the result for this
        // element's own shadow cannot introduce a composition cycle.
        auto size = RenderSize();
        auto& frame = mask->frame;
        frame.container.Children().RemoveAll();
        frame.container.Size({ size.Width, size.Height });
        if (size.Width <= 0 || size.Height <= 0) return;
        mask->source.SourceSize({ size.Width, size.Height });
        frame.scale = frame.scaleY = layoutScale;
        render(frame, { 0, 0, size.Width, size.Height }, 1);
    }

    composition::CompositionBrush Shape::GetAlphaMask()
    {
        tracking.check_thread();
        auto compositor = GetVisualInternal().Compositor();
        if (!mask || mask->brush.Compositor() != compositor)
            mask = std::make_shared<Mask>(compositor);
        update_mask();
        return mask->brush;
    }

    void Shape::paint(Surface& surface, Rect const& rect, double opacity)
    {
        render(surface, rect, opacity);
        if (mask) update_mask();
    }
}
