// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.Transform2DEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct Transform2DEffect : EffectBase<Transform2DEffect, Transform2DEffectT, CLSID_D2D12DAffineTransform, 1, 4>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(InterpolationMode, CanvasImageInterpolation, CanvasImageInterpolation::Linear, true)
        EFFECT_PROPERTY(BorderMode, EffectBorderMode, EffectBorderMode::Soft, true)
        EFFECT_PROPERTY(TransformMatrix, Matrix3x2, (Matrix3x2{ 1, 0, 0, 1, 0, 0 }), true)
        EFFECT_PROPERTY(Sharpness, float, 0.0f, value >= 0.0f && value <= 1.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(InterpolationMode, D2D1_2DAFFINETRANSFORM_PROP_INTERPOLATION_MODE, DIRECT),
            EFFECT_MAP(BorderMode, D2D1_2DAFFINETRANSFORM_PROP_BORDER_MODE, DIRECT),
            EFFECT_MAP(TransformMatrix, D2D1_2DAFFINETRANSFORM_PROP_TRANSFORM_MATRIX, DIRECT),
            EFFECT_MAP(Sharpness, D2D1_2DAFFINETRANSFORM_PROP_SHARPNESS, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
