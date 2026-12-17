// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.SepiaEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct SepiaEffect : EffectBase<SepiaEffect, SepiaEffectT, CLSID_D2D1Sepia, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Intensity, float, 0.5f, value >= 0.0f && value <= 1.0f)
        EFFECT_PROPERTY(AlphaMode, CanvasAlphaMode, CanvasAlphaMode::Premultiplied, value != CanvasAlphaMode::Ignore)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Intensity, D2D1_SEPIA_PROP_INTENSITY, DIRECT),
            EFFECT_MAP(AlphaMode, D2D1_SEPIA_PROP_ALPHA_MODE, COLORMATRIX_ALPHA_MODE),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
