// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ParallaxView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ParallaxView : generated::ParallaxViewT<ParallaxView>
    {
        ParallaxView();
        ~ParallaxView();
        static auto DefaultHorizontalSourceOffsetKind() { return ParallaxSourceOffsetKind::Relative; }
        static auto DefaultVerticalSourceOffsetKind() { return ParallaxSourceOffsetKind::Relative; }
        static bool DefaultIsHorizontalShiftClamped() { return true; }
        static bool DefaultIsVerticalShiftClamped() { return true; }
        static double DefaultMaxHorizontalShiftRatio() { return 1.; }
        static double DefaultMaxVerticalShiftRatio() { return 1.; }
        void RefreshAutomaticHorizontalOffsets();
        void RefreshAutomaticVerticalOffsets();
        Visuals children() override { return Child() ? Visuals{ Child() } : Visuals{}; }
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool live) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;

    private:
        using Viewer = Controls::ScrollViewer;
        using Presenter = Controls::Primitives::ScrollPresenter;
        using Properties = UI::Composition::CompositionPropertySet;

        struct Axis
        {
            float start{}, end{}, slope{}, anchor{}, adjustment{};
            bool clamped{};
            bool operator==(Axis const&) const = default;
            float translate(float position) const;
        };
        static Visual find_scroller(Visual const&);
        void bind_source();
        void discover();
        void detach();
        void refresh();
        void stop();
        void unwatch();
        Axis offsets(bool horizontal, double extent, double viewport, double zoom, double pan,
            std::optional<double> origin, double adjustment);
        void animate(int axis, Axis const&, Properties const&, bool presenter);

        weak_ref<Element> alignedChild;
        int64_t horizontalToken{}, verticalToken{};
        Element::LayoutUpdated_revoker sourceLayout;
        Element::Loaded_revoker sourceLoaded;
        Viewer::ViewChanged_revoker viewerChanged;
        Presenter::ViewChanged_revoker presenterChanged;
        weak_ref<Visual> scroller, target;
        UI::Composition::Visual animated{ nullptr };
        std::optional<Axis> axes[2];
        Vector original{}, appliedVector{};
        bool software{}, translating{}, updating{};
    };
}
