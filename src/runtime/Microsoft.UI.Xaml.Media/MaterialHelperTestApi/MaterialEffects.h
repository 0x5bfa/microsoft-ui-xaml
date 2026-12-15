// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Private.Composition.Effects/CompositionEffects/CompositionEffects.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation::effects
{
    namespace graph = winrt::Microsoft::UI::Private::Composition::Effects;
    using Effect = winrt::Windows::Graphics::Effects::IGraphicsEffect;
    using Source = winrt::Windows::Graphics::Effects::IGraphicsEffectSource;
    using Color = winrt::Windows::UI::Color;
    using Parameter = UI::Composition::CompositionEffectSourceParameter;

    inline Effect flood(hstring const& name, Color color = {})
    {
        auto effect = graph::make_color_source();
        effect.Name(name);
        effect.Color(color);
        return effect;
    }

    inline Effect composite(Source const& background, Source const& foreground,
        graph::CanvasComposite mode = graph::CanvasComposite::SourceOver)
    {
        auto effect = graph::make_composite_step();
        effect.Mode(mode);
        effect.Destination(background);
        effect.Source(foreground);
        return effect;
    }

    inline Effect tiled_noise()
    {
        auto effect = graph::make_border();
        effect.Source(Parameter{ L"Noise" });
        effect.ExtendX(graph::CanvasEdgeBehavior::Wrap);
        effect.ExtendY(graph::CanvasEdgeBehavior::Wrap);
        return effect;
    }
}
