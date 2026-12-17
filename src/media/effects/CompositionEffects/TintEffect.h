// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.TintEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct TintEffect : EffectBase<TintEffect, TintEffectT, CLSID_D2D1Tint, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Color, UIColor, (UIColor{ 255, 255, 255, 255 }), true)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Color, D2D1_TINT_PROP_COLOR, COLOR_TO_VECTOR4),
            EFFECT_MAP(ClampOutput, D2D1_TINT_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
