// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime { struct AlphaMask; }

#include "Shapes.Shape.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/Geometry/GeometryDrawing.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Shape : generated::ShapeT<Shape>
    {
        using Outline = mux::runtime::geometry::Outline;
        using Subscriptions = mux::runtime::geometry::Subscriptions;

        static double DefaultStrokeThickness() { return 1.; }
        static double DefaultStrokeMiterLimit() { return 10.; }
        Object initial(Property const&) override;
        void changed(Property const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        Media::Transform GeometryTransform();
        UI::Composition::CompositionBrush GetAlphaMask();
        void paint(Surface&, Rect const&, double) override;
        bool contains(float x, float y);

    protected:
        // Rectangles and ellipses construct their outlines at the final size.
        // Other shapes stretch an existing geometry, leaving the pen unscaled.
        virtual bool uses_layout_size() const { return false; }
        virtual Outline outline(Size, Subscriptions&) { return {}; }
        Rect outline_rect(Size, bool rectangle);

    private:
        struct Drawing;
        Drawing const& drawing(Size);
        mux::runtime::Affine stretch_matrix(Size, Drawing const&);
        void render(Surface&, Rect const&, double);

        mux::runtime::tracker_ref<Media::DoubleCollection> dashes{ tracking };
        std::unique_ptr<Subscriptions> subscriptions;
        std::shared_ptr<Drawing> cached;
        std::shared_ptr<mux::runtime::AlphaMask> mask;
    };
}
