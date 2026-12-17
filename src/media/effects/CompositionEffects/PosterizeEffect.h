// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.PosterizeEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct PosterizeEffect : EffectBase<PosterizeEffect, PosterizeEffectT, CLSID_D2D1Posterize, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(RedValueCount, int32_t, 4, value >= 2 && value <= 16)
        EFFECT_PROPERTY(GreenValueCount, int32_t, 4, value >= 2 && value <= 16)
        EFFECT_PROPERTY(BlueValueCount, int32_t, 4, value >= 2 && value <= 16)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(RedValueCount, D2D1_POSTERIZE_PROP_RED_VALUE_COUNT, DIRECT),
            EFFECT_MAP(GreenValueCount, D2D1_POSTERIZE_PROP_GREEN_VALUE_COUNT, DIRECT),
            EFFECT_MAP(BlueValueCount, D2D1_POSTERIZE_PROP_BLUE_VALUE_COUNT, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
