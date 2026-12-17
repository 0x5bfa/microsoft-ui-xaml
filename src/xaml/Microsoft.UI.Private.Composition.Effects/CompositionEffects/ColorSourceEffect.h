// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.ColorSourceEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct ColorSourceEffect : EffectBase<ColorSourceEffect, ColorSourceEffectT, CLSID_D2D1Flood, 0, 1>
    {
        EFFECT_PROPERTY(Color, UIColor, (UIColor{ 255, 0, 0, 0 }), true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Color, D2D1_FLOOD_PROP_COLOR, COLOR_TO_VECTOR4),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
