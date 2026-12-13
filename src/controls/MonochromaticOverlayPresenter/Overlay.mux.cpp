// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "MonochromaticOverlayPresenter.mux.h"
#include "runtime/WinRT/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    void MonochromaticOverlayPresenter::paint(Surface& surface, Rect const& rect, double alpha)
    {
        Controls::implementation::Grid::paint(surface, rect, alpha);
        auto source = SourceElement();
        if (!source || source == self() || !surface.container || source.XamlRoot() != XamlRoot() ||
            rect.Width <= 0 || rect.Height <= 0) return;

        auto compositor = surface.container.Compositor();
        auto offset = TransformToVisual(source).TransformPoint({ 0, 0 });
        auto sample = compositor.CreateVisualSurface();
        sample.SourceVisual(Hosting::ElementCompositionPreview::GetElementVisual(source));
        sample.SourceOffset({ offset.X, offset.Y });
        sample.SourceSize({ rect.Width, rect.Height });
        auto original = compositor.CreateSurfaceBrush(sample);
        original.Stretch(UI::Composition::CompositionStretch::None);

        Surface::Fill fill{ rect };
        fill.compositionOpacity = float(std::clamp(alpha, 0., 1.));
        auto color = ReplacementColor();
        if (!color.A) fill.composition = original;
        else
        {
            // Replace RGB only. The source visual supplies the entire alpha channel.
            color.A = 255;
            auto mask = compositor.CreateMaskBrush();
            mask.Source(compositor.CreateColorBrush(color));
            mask.Mask(original);
            fill.composition = mask;
        }
        surface.submit(std::move(fill));
    }
}
