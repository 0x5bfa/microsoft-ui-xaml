// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ParallaxView/ParallaxView.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Preview = Xaml::Hosting::ElementCompositionPreview;

    ParallaxView::ParallaxView()
    {
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->bind_source();
        });
        LayoutUpdated([weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->refresh();
        });
    }

    ParallaxView::~ParallaxView()
    {
        try
        {
            unwatch();
            detach();
        }
        catch (hresult_error const&) {} // A compositor may have already shut down.
    }

    void ParallaxView::changing_root(bool live)
    {
        detach();
        FrameworkElement::changing_root(live);
    }

    void ParallaxView::unwatch()
    {
        if (auto item = alignedChild.get())
        {
            item.UnregisterPropertyChangedCallback(HorizontalAlignmentProperty(), horizontalToken);
            item.UnregisterPropertyChangedCallback(VerticalAlignmentProperty(), verticalToken);
        }
        alignedChild = {};
    }

    void ParallaxView::replacing(Property const& key, Object const& old, Object const& value)
    {
        FrameworkElement::replacing(key, old, value);
        if (&key == &ChildDescriptor && value && value != old) validate_child(value.as<Visual>());
    }

    void ParallaxView::replaced(Property const& key, Object const& old, Object const& value)
    {
        FrameworkElement::replaced(key, old, value);
        if (&key == &ChildDescriptor)
        {
            stop();
            unwatch();
            if (old) orphan(old.as<Visual>());
            if (auto item = Child())
            {
                adopt(item);
                if (auto fe = item.try_as<Element>())
                {
                    auto invalidate = [weak = get_weak()](auto const&, auto const&)
                    {
                        if (auto owner = weak.get()) owner->InvalidateArrange();
                    };
                    horizontalToken = fe.RegisterPropertyChangedCallback(HorizontalAlignmentProperty(), invalidate);
                    verticalToken = fe.RegisterPropertyChangedCallback(VerticalAlignmentProperty(), invalidate);
                    alignedChild = fe;
                }
            }
            InvalidateMeasure();
        }
        else if (&key == &SourceDescriptor)
        {
            bind_source();
            return;
        }
        else if (&key == &HorizontalShiftDescriptor || &key == &VerticalShiftDescriptor) InvalidateMeasure();
        else if (&key != &HorizontalSourceOffsetKindDescriptor && &key != &HorizontalSourceStartOffsetDescriptor &&
            &key != &HorizontalSourceEndOffsetDescriptor && &key != &IsHorizontalShiftClampedDescriptor &&
            &key != &MaxHorizontalShiftRatioDescriptor && &key != &VerticalSourceOffsetKindDescriptor &&
            &key != &VerticalSourceStartOffsetDescriptor && &key != &VerticalSourceEndOffsetDescriptor &&
            &key != &IsVerticalShiftClampedDescriptor && &key != &MaxVerticalShiftRatioDescriptor) return;
        refresh();
    }

    ParallaxView::Size ParallaxView::MeasureOverride(Size const& available)
    {
        Size wanted{};
        if (auto item = Child())
        {
            item.Measure({ float(available.Width + std::abs(HorizontalShift())),
                float(available.Height + std::abs(VerticalShift())) });
            wanted = item.DesiredSize();
        }
        return { std::isinf(available.Width) ? wanted.Width : available.Width,
            std::isinf(available.Height) ? wanted.Height : available.Height };
    }

    ParallaxView::Size ParallaxView::ArrangeOverride(Size const& size)
    {
        auto item = Child();
        if (!item) return size;
        auto fe = item.try_as<Element>();
        auto wanted = item.DesiredSize();
        Rect slot{ 0, 0, wanted.Width, wanted.Height };
        auto width = size.Width + float(std::abs(HorizontalShift()));
        auto height = size.Height + float(std::abs(VerticalShift()));

        // Reserve the full travel distance. A stretched perpendicular dimension
        // grows by the same ratio so the child can retain its aspect ratio.
        if (HorizontalShift() && slot.Width < width)
        {
            if (slot.Width > 0 && fe && std::isnan(fe.Height()) && fe.VerticalAlignment() == Xaml::VerticalAlignment::Stretch)
                slot.Height *= width / slot.Width;
            slot.Width = width;
        }
        if (VerticalShift() && slot.Height < height)
        {
            if (slot.Height > 0 && fe && std::isnan(fe.Width()) && fe.HorizontalAlignment() == Xaml::HorizontalAlignment::Stretch)
                slot.Width *= height / slot.Height;
            slot.Height = height;
        }
        if (fe)
        {
            float x = size.Width - slot.Width, y = size.Height - slot.Height;
            auto h = fe.HorizontalAlignment();
            auto v = fe.VerticalAlignment();
            if (h == Xaml::HorizontalAlignment::Center || (h == Xaml::HorizontalAlignment::Stretch && x > 0)) slot.X = x / 2;
            else if (h == Xaml::HorizontalAlignment::Right) slot.X = x;
            if (v == Xaml::VerticalAlignment::Center || (v == Xaml::VerticalAlignment::Stretch && y > 0)) slot.Y = y / 2;
            else if (v == Xaml::VerticalAlignment::Bottom) slot.Y = y;
        }
        item.Arrange(slot);
        auto clip = Clip().try_as<Media::RectangleGeometry>();
        if (!clip)
        {
            clip = Media::RectangleGeometry();
            Clip(clip);
        }
        Rect rect{ 0, 0, size.Width, size.Height };
        if (clip.Rect() != rect) clip.Rect(rect);
        return size;
    }

    ParallaxView::Visual ParallaxView::find_scroller(Visual const& root)
    {
        if (!root || root.try_as<Viewer>() || root.try_as<Presenter>()) return root;
        auto parts = node(root).children();
        for (auto const& child : parts)
            if (child.try_as<Viewer>() || child.try_as<Presenter>()) return child;
        for (auto const& child : parts)
            if (auto nested = find_scroller(child)) return nested;
        return nullptr;
    }

    void ParallaxView::detach()
    {
        sourceLayout.revoke();
        sourceLoaded.revoke();
        viewerChanged.revoke();
        presenterChanged.revoke();
        scroller = {};
        stop();
    }

    void ParallaxView::bind_source()
    {
        detach();
        if (auto element = Source().try_as<Element>())
        {
            // Templated sources such as ListView and ScrollView may replace their scroller.
            auto identify = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->discover();
            };
            sourceLayout = element.LayoutUpdated(auto_revoke, identify);
            sourceLoaded = element.Loaded(auto_revoke, identify);
        }
        discover();
    }

    void ParallaxView::discover()
    {
        auto current = find_scroller(Source());
        if (current != scroller.get())
        {
            stop();
            viewerChanged.revoke();
            presenterChanged.revoke();
            scroller = current;
            auto updateView = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->refresh();
            };
            if (auto viewer = current.try_as<Viewer>()) viewerChanged = viewer.ViewChanged(auto_revoke, updateView);
            else if (auto presenter = current.try_as<Presenter>()) presenterChanged = presenter.ViewChanged(auto_revoke, updateView);
        }
        refresh();
    }

    void ParallaxView::RefreshAutomaticHorizontalOffsets()
    {
        if (HorizontalSourceOffsetKind() == ParallaxSourceOffsetKind::Relative && HorizontalShift()) refresh();
    }

    void ParallaxView::RefreshAutomaticVerticalOffsets()
    {
        if (VerticalSourceOffsetKind() == ParallaxSourceOffsetKind::Relative && VerticalShift()) refresh();
    }

    ParallaxView::Axis ParallaxView::offsets(bool horizontal, double extent, double viewport, double zoom,
        double pan, std::optional<double> origin, double adjustment)
    {
        auto shift = horizontal ? HorizontalShift() : VerticalShift();
        auto kind = horizontal ? HorizontalSourceOffsetKind() : VerticalSourceOffsetKind();
        auto start = horizontal ? HorizontalSourceStartOffset() : VerticalSourceStartOffset();
        auto end = horizontal ? HorizontalSourceEndOffset() : VerticalSourceEndOffset();
        auto ratio = std::max(0., horizontal ? MaxHorizontalShiftRatio() : MaxVerticalShiftRatio());
        bool clamp = horizontal ? IsHorizontalShiftClamped() : IsVerticalShiftClamped();
        if (!shift) return {};

        if (kind == ParallaxSourceOffsetKind::Relative)
        {
            if (origin)
            {
                auto size = horizontal ? ActualWidth() : ActualHeight();
                start = (*origin + start) * zoom - viewport - pan;
                end = (*origin + size + end) * zoom + pan;
            }
            else
            {
                start = start * zoom - pan;
                end = std::max(0., (extent + end) * zoom - viewport) + pan;
            }
        }
        else
        {
            // Absolute offsets beyond the unzoomed scroll range stay in viewport units.
            if (start > 0) start *= zoom;
            if (extent > viewport)
            {
                auto range = extent - viewport;
                end = std::max(0., std::min(end, range) * zoom) + std::max(0., end - range);
            }
            else end = std::max(0., (extent + std::min(0., end)) * zoom - viewport) + std::max(0., end);
        }

        if (start == end || (clamp && end < start)) return {};
        auto slope = std::min(ratio, std::abs(shift) / (end - start));
        return { float(start), float(end), float(shift > 0 ? -slope : slope),
            float(shift > 0 ? start : end), float(adjustment), clamp };
    }

    float ParallaxView::Axis::translate(float position) const
    {
        position += adjustment;
        if (clamped) position = std::clamp(position, start, end);
        return slope * (position - anchor);
    }

    void ParallaxView::refresh()
    {
        if (updating) return;
        updating = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ updating };
        auto item = Child();
        auto current = scroller.get();
        if (!item || !current || (!HorizontalShift() && !VerticalShift()))
        {
            stop();
            return;
        }

        auto viewer = current.try_as<Viewer>();
        auto presenter = current.try_as<Presenter>();
        auto content = viewer ? viewer.Content().try_as<Visual>() : presenter.Content();
        auto zoom = viewer ? viewer.ZoomFactor() : presenter.ZoomFactor();
        if (!(zoom > 0)) return;
        auto panRatio = viewer && viewer.ZoomMode() == Controls::ZoomMode::Disabled ? .1 : 1.;
        std::optional<double> originX, originY;
        if (content)
            for (auto parent = visual_parent(); parent; parent = node(parent).visual_parent())
            {
                if (parent != current) continue;
                auto origin = TransformToVisual(content).TransformPoint({ 0, 0 });
                originX = origin.X;
                originY = origin.Y;
                break;
            }

        // ScrollViewer reports zoomed extents. ScrollPresenter exposes its content size at scale 1.
        auto width = viewer ? viewer.ExtentWidth() / zoom : presenter.ExtentWidth();
        auto height = viewer ? viewer.ExtentHeight() / zoom : presenter.ExtentHeight();
        auto viewportWidth = viewer ? viewer.ViewportWidth() : presenter.ViewportWidth();
        auto viewportHeight = viewer ? viewer.ViewportHeight() : presenter.ViewportHeight();
        double adjustX{}, adjustY{};
        if (viewer)
        {
            auto fe = content.try_as<Element>();
            auto horizontal = fe ? fe.HorizontalAlignment() : viewer.HorizontalContentAlignment();
            auto vertical = fe ? fe.VerticalAlignment() : viewer.VerticalContentAlignment();
            adjustX = std::max(0., viewportWidth - width * zoom) * (horizontal == Xaml::HorizontalAlignment::Left ?
                0. : horizontal == Xaml::HorizontalAlignment::Right ? 1. : .5);
            adjustY = std::max(0., viewportHeight - height * zoom) * (vertical == Xaml::VerticalAlignment::Top ?
                0. : vertical == Xaml::VerticalAlignment::Bottom ? 1. : .5);
        }
        auto x = offsets(true, width, viewportWidth, zoom, panRatio * viewportWidth, originX, adjustX);
        auto y = offsets(false, height, viewportHeight, zoom, panRatio * viewportHeight, originY, adjustY);
        bool useComposition = host() && host()->composition;
        if (target.get() != item || (software && useComposition) || (animated && !useComposition))
        {
            stop();
            target = item;
        }
        if (useComposition)
        {
            if (!animated)
            {
                animated = Preview::GetElementVisual(item);
                auto& state = node(item).compositionState;
                translating = state && state->translating;
                Preview::SetIsTranslationEnabled(item, true);
                original = {};
                animated.Properties().TryGetVector3(L"Translation", original);
            }
            auto properties = viewer ? Preview::GetScrollViewerManipulationPropertySet(viewer) :
                presenter.ExpressionAnimationSources();
            animate(0, x, properties, !!presenter);
            animate(1, y, properties, !!presenter);
        }
        else
        {
            auto baseline = item.Translation();
            if (!software || appliedVector != baseline) original = baseline;
            software = true;
            appliedVector = original;
            appliedVector.x += x.translate(float(viewer ? viewer.HorizontalOffset() : presenter.HorizontalOffset()));
            appliedVector.y += y.translate(float(viewer ? viewer.VerticalOffset() : presenter.VerticalOffset()));
            item.Translation(appliedVector);
        }
    }

    void ParallaxView::animate(int axis, Axis const& values, Properties const& source, bool presenter)
    {
        if (axes[axis] == values) return;
        hstring component = axis ? L".Y" : L".X";
        hstring position = presenter ? L"(source.Position" + component + L" - source.MinPosition" + component + L")" :
            L"-source.Translation" + component;
        position = L"(" + position + L" + adjustment)";
        if (values.clamped) position = L"Clamp(" + position + L", lowerBound, upperBound)";
        auto animation = animated.Compositor().CreateExpressionAnimation(L"slope * (" + position + L" - anchor)");
        animation.SetReferenceParameter(L"source", source);
        animation.SetScalarParameter(L"adjustment", values.adjustment);
        animation.SetScalarParameter(L"lowerBound", values.start);
        animation.SetScalarParameter(L"upperBound", values.end);
        animation.SetScalarParameter(L"anchor", values.anchor);
        animation.SetScalarParameter(L"slope", values.slope);
        animated.StartAnimation(L"Translation" + component, animation);
        axes[axis] = values;
    }

    void ParallaxView::stop()
    {
        auto item = target.get();
        if (animated)
        {
            animated.StopAnimation(L"Translation.X");
            animated.StopAnimation(L"Translation.Y");
            animated.Properties().InsertVector3(L"Translation", original);
            if (item && !translating) Preview::SetIsTranslationEnabled(item, false);
            animated = nullptr;
            axes[0].reset();
            axes[1].reset();
        }
        if (software && item && item.Translation() == appliedVector) item.Translation(original);
        software = false;
        target = {};
    }

    ParallaxSourceOffsetKind ParallaxView::DefaultHorizontalSourceOffsetKind() { return ParallaxSourceOffsetKind::Relative; }

    ParallaxSourceOffsetKind ParallaxView::DefaultVerticalSourceOffsetKind() { return ParallaxSourceOffsetKind::Relative; }

    bool ParallaxView::DefaultIsHorizontalShiftClamped() { return true; }

    bool ParallaxView::DefaultIsVerticalShiftClamped() { return true; }

    double ParallaxView::DefaultMaxHorizontalShiftRatio() { return 1.; }

    double ParallaxView::DefaultMaxVerticalShiftRatio() { return 1.; }

    ParallaxView::Visuals ParallaxView::children() { return Child() ? Visuals{ Child() } : Visuals{}; }
}
