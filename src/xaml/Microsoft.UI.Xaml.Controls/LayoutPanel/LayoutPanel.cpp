// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Layout/LayoutContext.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Panel/Panel.h"
#include "xaml/Microsoft.UI.Xaml.Controls/LayoutPanel/LayoutPanel.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    LayoutPanel::~LayoutPanel()
    {
        try { release(Layout()); }
        catch (...) { /* External layouts may have disconnected during shutdown. */ }
    }

    void LayoutPanel::release(Controls::Layout const& old)
    {
        if (old && context.get())
        {
            old.MeasureInvalidated(measureToken);
            old.ArrangeInvalidated(arrangeToken);
            old.UninitializeForContext(context.get());
            get_self<LayoutContext>(context.get())->panel = {};
            context.set(nullptr);
        }
    }

    void LayoutPanel::replaced(Property const& key, Object const& old, Object const& next)
    {
        Panel::replaced(key, old, next);
        if (&key == &LayoutDescriptor)
        {
            release(old.try_as<Controls::Layout>());
            if (auto layout = Layout())
            {
                Controls::LayoutContext ctx{ nullptr };
                if (layout.try_as<Controls::VirtualizingLayout>()) ctx = Controls::VirtualizingLayoutContext{};
                else ctx = Controls::NonVirtualizingLayoutContext{};
                get_self<LayoutContext>(ctx)->panel = self().as<Controls::Panel>();
                context.set(ctx);
                measureToken = layout.MeasureInvalidated([weak = get_weak()](auto const&, auto const&)
                {
                    if (auto owner = weak.get()) owner->InvalidateMeasure();
                });
                arrangeToken = layout.ArrangeInvalidated([weak = get_weak()](auto const&, auto const&)
                {
                    if (auto owner = weak.get()) owner->InvalidateArrange();
                });
                layout.InitializeForContext(ctx);
            }
        }
        InvalidateMeasure();
    }

    Xaml::Thickness LayoutPanel::inset()
    {
        auto p = Padding(), b = BorderThickness();
        return { p.Left + b.Left, p.Top + b.Top, p.Right + b.Right, p.Bottom + b.Bottom };
    }

    LayoutPanel::Size LayoutPanel::MeasureOverride(Size const& available)
    {
        auto p = inset();
        auto width = float(p.Left + p.Right), height = float(p.Top + p.Bottom);
        Size inner{ std::max(0.f, available.Width - width), std::max(0.f, available.Height - height) };
        Size result{};
        if (auto layout = Layout()) result = layout.Measure(context.get(), inner);
        else
            for (auto const& child : children())
            {
                child.Measure(inner);
                result.Width = std::max(result.Width, child.DesiredSize().Width);
                result.Height = std::max(result.Height, child.DesiredSize().Height);
            }
        return { result.Width + width, result.Height + height };
    }

    LayoutPanel::Size LayoutPanel::ArrangeOverride(Size const& size)
    {
        auto p = inset();
        auto width = float(p.Left + p.Right), height = float(p.Top + p.Bottom);
        Size inner{ std::max(0.f, size.Width - width), std::max(0.f, size.Height - height) };
        if (auto layout = Layout())
        {
            auto result = layout.Arrange(context.get(), inner);
            if (p.Left || p.Top)
                for (auto const& child : children())
                {
                    auto rect = node(child).layoutSlot;
                    rect.X += float(p.Left);
                    rect.Y += float(p.Top);
                    child.Arrange(rect);
                }
            return { result.Width + width, result.Height + height };
        }
        for (auto const& child : children()) child.Arrange({ float(p.Left), float(p.Top), inner.Width, inner.Height });
        return size;
    }

    Media::Brush LayoutPanel::BorderBrushProtected() { return BorderBrush(); }

    void LayoutPanel::BorderBrushProtected(Media::Brush const& value) { BorderBrush(value); }

    Xaml::Thickness LayoutPanel::BorderThicknessProtected() { return BorderThickness(); }

    void LayoutPanel::BorderThicknessProtected(Xaml::Thickness const& value) { BorderThickness(value); }

    Xaml::CornerRadius LayoutPanel::CornerRadiusProtected() { return CornerRadius(); }

    void LayoutPanel::CornerRadiusProtected(Xaml::CornerRadius const& value) { CornerRadius(value); }
}
