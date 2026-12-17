// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Layout/Layout.h"
#include "xaml/Microsoft.UI.Private.Controls/LayoutsTestHooks/LayoutsTestHooks.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void Layout::InitializeForContext(Context const& context)
    {
        if (!context) throw hresult_invalid_argument();
        if (auto typed = context.try_as<Controls::VirtualizingLayoutContext>())
            return get_strong().as<Controls::IVirtualizingLayoutOverrides>().InitializeForContextCore(typed);
        auto children = context.as<Controls::NonVirtualizingLayoutContext>();
        return get_strong().as<Controls::INonVirtualizingLayoutOverrides>().InitializeForContextCore(children);
    }

    void Layout::UninitializeForContext(Context const& context)
    {
        if (!context) throw hresult_invalid_argument();
        if (auto typed = context.try_as<Controls::VirtualizingLayoutContext>())
            return get_strong().as<Controls::IVirtualizingLayoutOverrides>().UninitializeForContextCore(typed);
        auto children = context.as<Controls::NonVirtualizingLayoutContext>();
        return get_strong().as<Controls::INonVirtualizingLayoutOverrides>().UninitializeForContextCore(children);
    }

    Layout::Size Layout::Measure(Context const& context, Size const& size)
    {
        if (!context) throw hresult_invalid_argument();
        if (auto typed = context.try_as<Controls::VirtualizingLayoutContext>())
            return get_strong().as<Controls::IVirtualizingLayoutOverrides>().MeasureOverride(typed, size);
        auto children = context.as<Controls::NonVirtualizingLayoutContext>();
        return get_strong().as<Controls::INonVirtualizingLayoutOverrides>().MeasureOverride(children, size);
    }

    Layout::Size Layout::Arrange(Context const& context, Size const& size)
    {
        if (!context) throw hresult_invalid_argument();
        if (auto typed = context.try_as<Controls::VirtualizingLayoutContext>())
            return get_strong().as<Controls::IVirtualizingLayoutOverrides>().ArrangeOverride(typed, size);
        auto children = context.as<Controls::NonVirtualizingLayoutContext>();
        return get_strong().as<Controls::INonVirtualizingLayoutOverrides>().ArrangeOverride(children, size);
    }

    void Layout::InvalidateMeasure()
    {
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::Layout, Object>>(
            L"Microsoft.UI.Xaml.Controls.Layout.MeasureInvalidated", get_strong().as<Controls::Layout>(), Object{ nullptr });
    }

    void Layout::InvalidateArrange()
    {
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::Layout, Object>>(
            L"Microsoft.UI.Xaml.Controls.Layout.ArrangeInvalidated", get_strong().as<Controls::Layout>(), Object{ nullptr });
    }

    void Layout::SetLayoutAnchorInfoDbg(int index, double offset)
    {
        using Hooks = UI::Private::Controls::implementation::LayoutsTestHooks;
        auto previous = anchorInfo;
        anchorInfo = { index, offset };
        if (previous.Index != index && Hooks::onLayoutAnchorIndexChanged)
            Hooks::onLayoutAnchorIndexChanged(get_strong().as<Controls::Layout>(), nullptr);
        if (previous.Offset != offset && Hooks::onLayoutAnchorOffsetChanged)
            Hooks::onLayoutAnchorOffsetChanged(get_strong().as<Controls::Layout>(), nullptr);
    }

    hstring Layout::LayoutId() const { return layoutId; }

    void Layout::LayoutId(hstring const& value) { layoutId = value; }

    Layout::Order Layout::IndexBasedLayoutOrientation() { return forcedOrder.value_or(order); }

    void Layout::SetIndexBasedLayoutOrientation(Order value) { order = value; }

    Controls::ItemCollectionTransitionProvider Layout::CreateDefaultItemTransitionProvider() { return nullptr; }

    void Layout::changed(Property const& key)
    {
        DependencyObject::changed(key);
        InvalidateMeasure();
    }
}
