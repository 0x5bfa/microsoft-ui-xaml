// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.SpotSpecularEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct SpotSpecularEffect : EffectBase<SpotSpecularEffect, SpotSpecularEffectT, CLSID_D2D1SpotSpecular, 1, 10>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(LightPosition, Vector3, (Vector3{ 0.0f, 0.0f, 0.0f }), true)
        EFFECT_PROPERTY(LightTarget, Vector3, (Vector3{ 0.0f, 0.0f, 0.0f }), true)
        EFFECT_PROPERTY(Focus, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LimitingConeAngle, float, pi / 2.0f, true)
        EFFECT_PROPERTY(SpecularExponent, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(SpecularAmount, float, 1.0f, value >= 0.0f && value <= 10000.0f)
        EFFECT_PROPERTY(HeightMapScale, float, 1.0f, value >= -10000.0f && value <= 10000.0f)
        EFFECT_PROPERTY(LightColor, UIColor, (UIColor{ 255, 255, 255, 255 }), true)
        EFFECT_PROPERTY(HeightMapKernelSize, Vector2, (Vector2{ 1.0f, 1.0f }), valid_kernel(value))
        EFFECT_PROPERTY(HeightMapInterpolationMode, CanvasImageInterpolation, CanvasImageInterpolation::Linear, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(LightPosition, D2D1_SPOTSPECULAR_PROP_LIGHT_POSITION, DIRECT),
            EFFECT_MAP(LightTarget, D2D1_SPOTSPECULAR_PROP_POINTS_AT, DIRECT),
            EFFECT_MAP(Focus, D2D1_SPOTSPECULAR_PROP_FOCUS, DIRECT),
            EFFECT_MAP(LimitingConeAngle, D2D1_SPOTSPECULAR_PROP_LIMITING_CONE_ANGLE, RADIANS_TO_DEGREES),
            EFFECT_MAP(SpecularExponent, D2D1_SPOTSPECULAR_PROP_SPECULAR_EXPONENT, DIRECT),
            EFFECT_MAP(SpecularAmount, D2D1_SPOTSPECULAR_PROP_SPECULAR_CONSTANT, DIRECT),
            EFFECT_MAP(HeightMapScale, D2D1_SPOTSPECULAR_PROP_SURFACE_SCALE, DIRECT),
            EFFECT_MAP(LightColor, D2D1_SPOTSPECULAR_PROP_COLOR, COLOR_TO_VECTOR3),
            EFFECT_MAP(HeightMapKernelSize, D2D1_SPOTSPECULAR_PROP_KERNEL_UNIT_LENGTH, DIRECT),
            EFFECT_MAP(HeightMapInterpolationMode, D2D1_SPOTSPECULAR_PROP_SCALE_MODE, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
