// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/VirtualizingStackPanel/VirtualizingStackPanel.h"
#include "xaml/Microsoft.UI.Xaml.Controls/VirtualizingStackPanel/CleanUpVirtualizedItemEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    static constexpr auto cleanupEvent = L"Microsoft.UI.Xaml.Controls.VirtualizingStackPanel.CleanUpVirtualizedItemEvent";

    ItemLayout::Options VirtualizingStackPanel::options()
    {
        auto result = VirtualizingPanel::options();
        auto owner = ItemLayout::owner_of(*this);
        result.recycle = owner && GetVirtualizationMode(owner) == Controls::VirtualizationMode::Recycling;
        result.cancelCleanup = [this](Object const& value, Visual const& child)
        {
            if (!has_handler(cleanupEvent)) return false;
            auto args = make<CleanUpVirtualizedItemEventArgs>(self(), value, child);
            OnCleanUpVirtualizedItem(args);
            return args.Cancel();
        };
        return result;
    }

    void VirtualizingStackPanel::OnCleanUpVirtualizedItem(Controls::CleanUpVirtualizedItemEventArgs const& args)
    {
        raise<Controls::CleanUpVirtualizedItemEventHandler>(cleanupEvent, self(), args);
    }

    void VirtualizingStackPanel::set_virtualizing(Controls::ItemsControl const& owner)
    {
        auto old = virtualized.get();
        if (old == owner) return;
        virtualized = owner;
        if (old) node(old).update(IsVirtualizingDescriptor, Source::Inherited, std::nullopt);
        if (owner) node(owner).update(IsVirtualizingDescriptor, Source::Inherited, box_value(true));
    }

    VirtualizingStackPanel::Size VirtualizingStackPanel::MeasureOverride(Size const& available)
    {
        auto desired = VirtualizingPanel::MeasureOverride(available);
        set_virtualizing(layout.virtualizing ? ItemLayout::owner_of(*this) : nullptr);
        return desired;
    }

    void VirtualizingStackPanel::changing_root(bool connected)
    {
        if (!connected) set_virtualizing(nullptr);
        VirtualizingPanel::changing_root(connected);
    }

    void VirtualizingStackPanel::changed(Property const& property)
    {
        VirtualizingPanel::changed(property);
        if (&property == &AreScrollSnapPointsRegularDescriptor || &property == &OrientationDescriptor)
            notify_snap_points();
    }

    VirtualizingStackPanel::Axis VirtualizingStackPanel::DefaultOrientation() { return Axis::Vertical; }

    Controls::VirtualizationMode VirtualizingStackPanel::DefaultVirtualizationMode() { return Controls::VirtualizationMode::Recycling; }

    VirtualizingStackPanel::Axis VirtualizingStackPanel::axis() { return Orientation(); }

    bool VirtualizingStackPanel::regular() { return AreScrollSnapPointsRegular(); }
}
