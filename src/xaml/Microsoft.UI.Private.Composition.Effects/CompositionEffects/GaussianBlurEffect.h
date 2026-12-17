// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.GaussianBlurEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct GaussianBlurEffect : EffectBase<GaussianBlurEffect, GaussianBlurEffectT, CLSID_D2D1GaussianBlur, 1, 3>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(BlurAmount, float, 3.0f, value >= 0.0f && value <= 250.0f)
        EFFECT_PROPERTY(Optimization, EffectOptimization, EffectOptimization::Balanced, true)
        EFFECT_PROPERTY(BorderMode, EffectBorderMode, EffectBorderMode::Soft, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(BlurAmount, D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, DIRECT),
            EFFECT_MAP(Optimization, D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, DIRECT),
            EFFECT_MAP(BorderMode, D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
