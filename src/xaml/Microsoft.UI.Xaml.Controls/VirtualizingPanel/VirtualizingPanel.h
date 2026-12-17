// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.VirtualizingPanel.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/VirtualizingPanel/ItemLayout.h"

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
        void AddInternalChild(Visual const& value);
        void InsertInternalChild(int32_t index, Visual const& value);
        void RemoveInternalChildRange(int32_t index, int32_t range);
        virtual void OnItemsChanged(Object const&, Args const&);
        virtual void OnClearChildren();
        virtual void BringIndexIntoView(int32_t index);
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;

        // Both OrientedVirtualizingPanel and CarouselPanel expose the same
        // scrolling contract. Its state belongs to their common items host.
        bool CanVerticallyScroll();
        void CanVerticallyScroll(bool);
        bool CanHorizontallyScroll();
        void CanHorizontallyScroll(bool);
        double ExtentWidth();
        double ExtentHeight();
        double ViewportWidth();
        double ViewportHeight();
        double HorizontalOffset();
        double VerticalOffset();
        Object ScrollOwner();
        void ScrollOwner(Object const&);
        void SetHorizontalOffset(double value);
        void SetVerticalOffset(double value);
        void LineUp();
        void LineDown();
        void LineLeft();
        void LineRight();
        void PageUp();
        void PageDown();
        void PageLeft();
        void PageRight();
        void MouseWheelUp();
        void MouseWheelDown();
        void MouseWheelLeft();
        void MouseWheelRight();
        Rect MakeVisible(Visual const&, Rect const&);

        bool AreHorizontalSnapPointsRegular();
        bool AreVerticalSnapPointsRegular();
        Points GetIrregularSnapPoints(Axis, Alignment);
        float GetRegularSnapPoints(Axis, Alignment, float& offset);

    protected:
        virtual Axis axis();
        virtual bool regular();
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
