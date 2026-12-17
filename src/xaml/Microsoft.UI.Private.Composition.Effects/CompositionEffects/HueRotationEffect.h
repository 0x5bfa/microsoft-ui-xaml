// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.HueRotationEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct HueRotationEffect : EffectBase<HueRotationEffect, HueRotationEffectT, CLSID_D2D1HueRotation, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Angle, float, 0.0f, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Angle, D2D1_HUEROTATION_PROP_ANGLE, RADIANS_TO_DEGREES),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
