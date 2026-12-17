// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.ColorMatrixEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct ColorMatrixEffect : EffectBase<ColorMatrixEffect, ColorMatrixEffectT, CLSID_D2D1ColorMatrix, 1, 3>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(ColorMatrix, Matrix5x4, (Matrix5x4{
            1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1,
            0, 0, 0, 0 }), true)
        EFFECT_PROPERTY(AlphaMode, CanvasAlphaMode, CanvasAlphaMode::Premultiplied, value != CanvasAlphaMode::Ignore)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(ColorMatrix, D2D1_COLORMATRIX_PROP_COLOR_MATRIX, DIRECT),
            EFFECT_MAP(AlphaMode, D2D1_COLORMATRIX_PROP_ALPHA_MODE, COLORMATRIX_ALPHA_MODE),
            EFFECT_MAP(ClampOutput, D2D1_COLORMATRIX_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
