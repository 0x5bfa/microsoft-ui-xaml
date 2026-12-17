// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_CONTEXTS)
    int32_t VirtualizingLayoutContext::ItemCountCore()
    {
        if (auto host = panel.get()) return int32_t(host.Children().Size());
        if (auto host = repeater.get())
            if (auto source = host.ItemsSourceView()) return source.Count();
        return 0;
    }

    VirtualizingLayoutContext::Object VirtualizingLayoutContext::GetItemAtCore(int32_t index)
    {
        if (auto host = panel.get()) return host.Children().GetAt(index);
        if (auto host = repeater.get())
            if (auto source = host.ItemsSourceView()) return source.GetAt(index);
        throw hresult_out_of_bounds();
    }

    Xaml::UIElement VirtualizingLayoutContext::GetOrCreateElementAtCore(int32_t index, Options options)
    {
        if (auto host = panel.get()) return host.Children().GetAt(index);
        auto host = repeater.get();
        if (!host) throw hresult_illegal_method_call();
        return get_self<ItemsRepeater>(host)->realize(index, options);
    }

    void VirtualizingLayoutContext::RecycleElementCore(Xaml::UIElement const& value)
    {
        if (auto host = repeater.get()) get_self<ItemsRepeater>(host)->recycle(value);
    }
#else
#include "Controls.VirtualizingLayoutContext.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    int32_t VirtualizingLayoutContext::ItemCount() { return overridable().ItemCountCore(); }

    VirtualizingLayoutContext::Object VirtualizingLayoutContext::GetItemAt(int32_t index) { return overridable().GetItemAtCore(index); }

    VirtualizingLayoutContext::Rect VirtualizingLayoutContext::RealizationRect() { return overridable().RealizationRectCore(); }

    VirtualizingLayoutContext::Rect VirtualizingLayoutContext::VisibleRect() { return overridable().VisibleRectCore(); }

    Xaml::UIElement VirtualizingLayoutContext::GetOrCreateElementAt(int32_t index, Options options )
    {
            return overridable().GetOrCreateElementAtCore(index, options);
        }

    void VirtualizingLayoutContext::RecycleElement(Xaml::UIElement const& value) { overridable().RecycleElementCore(value); }

    int32_t VirtualizingLayoutContext::RecommendedAnchorIndex() { return overridable().RecommendedAnchorIndexCore(); }

    VirtualizingLayoutContext::Point VirtualizingLayoutContext::LayoutOrigin() { return overridable().LayoutOriginCore(); }

    void VirtualizingLayoutContext::LayoutOrigin(Point const& value) { overridable().LayoutOriginCore(value); }

    VirtualizingLayoutContext::Rect VirtualizingLayoutContext::RealizationRectCore() { return realization; }

    VirtualizingLayoutContext::Rect VirtualizingLayoutContext::VisibleRectCore() { return viewport; }

    int32_t VirtualizingLayoutContext::RecommendedAnchorIndexCore() { return anchor; }

    VirtualizingLayoutContext::Point VirtualizingLayoutContext::LayoutOriginCore() { return origin; }

    void VirtualizingLayoutContext::LayoutOriginCore(Point const& value) { origin = value; }
}
#endif
