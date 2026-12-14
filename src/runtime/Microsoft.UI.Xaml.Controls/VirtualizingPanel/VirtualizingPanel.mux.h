// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.VirtualizingPanel.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/VirtualizingPanel/ItemLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct VirtualizingPanel : generated::VirtualizingPanelT<VirtualizingPanel>
    {
        using Axis = Controls::Orientation;
        using Alignment = Primitives::SnapPointsAlignment;
        using Points = winrt::Windows::Foundation::Collections::IVectorView<float>;
        using Args = Controls::Primitives::ItemsChangedEventArgs;

        ~VirtualizingPanel();
        Controls::ItemContainerGenerator ItemContainerGenerator();
        void AddInternalChild(Visual const& value) { Children().Append(value); }
        void InsertInternalChild(int32_t index, Visual const& value);
        void RemoveInternalChildRange(int32_t index, int32_t range);
        virtual void OnItemsChanged(Object const&, Args const&);
        virtual void OnClearChildren();
        virtual void BringIndexIntoView(int32_t index);
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;

        // Both OrientedVirtualizingPanel and CarouselPanel expose the same
        // scrolling contract. Its state belongs to their common items host.
        bool CanVerticallyScroll() { return layout.canVertical; }
        void CanVerticallyScroll(bool);
        bool CanHorizontallyScroll() { return layout.canHorizontal; }
        void CanHorizontallyScroll(bool);
        double ExtentWidth() { return layout.extent.Width; }
        double ExtentHeight() { return layout.extent.Height; }
        double ViewportWidth() { return layout.viewport.Width; }
        double ViewportHeight() { return layout.viewport.Height; }
        double HorizontalOffset() { return layout.x; }
        double VerticalOffset() { return layout.y; }
        Object ScrollOwner();
        void ScrollOwner(Object const&);
        void SetHorizontalOffset(double value) { layout.set_offset(*this, true, value); }
        void SetVerticalOffset(double value) { layout.set_offset(*this, false, value); }
        void LineUp() { SetVerticalOffset(VerticalOffset() - 16); }
        void LineDown() { SetVerticalOffset(VerticalOffset() + 16); }
        void LineLeft() { SetHorizontalOffset(HorizontalOffset() - 16); }
        void LineRight() { SetHorizontalOffset(HorizontalOffset() + 16); }
        void PageUp() { SetVerticalOffset(VerticalOffset() - ViewportHeight()); }
        void PageDown() { SetVerticalOffset(VerticalOffset() + ViewportHeight()); }
        void PageLeft() { SetHorizontalOffset(HorizontalOffset() - ViewportWidth()); }
        void PageRight() { SetHorizontalOffset(HorizontalOffset() + ViewportWidth()); }
        void MouseWheelUp() { SetVerticalOffset(VerticalOffset() - 48); }
        void MouseWheelDown() { SetVerticalOffset(VerticalOffset() + 48); }
        void MouseWheelLeft() { SetHorizontalOffset(HorizontalOffset() - 48); }
        void MouseWheelRight() { SetHorizontalOffset(HorizontalOffset() + 48); }
        Rect MakeVisible(Visual const&, Rect const&);

        bool AreHorizontalSnapPointsRegular() { return axis() == Axis::Horizontal && regular(); }
        bool AreVerticalSnapPointsRegular() { return axis() == Axis::Vertical && regular(); }
        Points GetIrregularSnapPoints(Axis, Alignment);
        float GetRegularSnapPoints(Axis, Alignment, float& offset);

    protected:
        virtual Axis axis() { return Axis::Vertical; }
        virtual bool regular() { return true; }
        virtual ItemLayout::Options options();
        void notify_snap_points();
        ItemLayout layout{ tracking };

    private:
        struct SnapPoints
        {
            Axis axis;
            bool regular;
            float leading, trailing, interval;
            std::vector<std::pair<float, float>> lines;
            bool operator==(SnapPoints const&) const = default;
        };
        SnapPoints snap_points();
        std::optional<SnapPoints> queried;
        weak_ref<Controls::ItemContainerGenerator> generator;
        weak_ref<Controls::ScrollViewer> scrollOwner;
        event_token itemsToken{};
    };
}
