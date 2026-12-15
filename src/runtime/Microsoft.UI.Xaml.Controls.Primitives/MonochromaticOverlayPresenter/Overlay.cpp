// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "MonochromaticOverlayPresenter.mux.h"
#include "runtime/Microsoft.UI.Private.Composition.Effects/CompositionEffects/CompositionEffects.mux.h"
#include "runtime/winrt/Host.h"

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
        if (!overlayFactory || color != overlayColor || overlayFactory.Compositor() != compositor)
        {
            auto effect = UI::Private::Composition::Effects::make_color_matrix();
            effect.Source(UI::Composition::CompositionEffectSourceParameter{ L"source" });
            // Transparent uses the identity matrix. Otherwise replace only RGB
            // and preserve the source alpha, regardless of replacement opacity.
            if (color.A)
            {
                UI::Private::Composition::Effects::Matrix5x4 matrix{};
                matrix.M44 = 1;
                matrix.M51 = color.R / 255.f;
                matrix.M52 = color.G / 255.f;
                matrix.M53 = color.B / 255.f;
                effect.ColorMatrix(matrix);
            }
            overlayFactory = compositor.CreateEffectFactory(effect);
            overlayColor = color;
        }
        auto overlay = overlayFactory.CreateBrush();
        overlay.SetSourceParameter(L"source", original);
        fill.composition = overlay;
        surface.submit(std::move(fill));
    }
}
