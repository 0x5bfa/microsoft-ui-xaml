// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.SaturationEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct SaturationEffect : EffectBase<SaturationEffect, SaturationEffectT, CLSID_D2D1Saturation, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Saturation, float, 0.5f, value >= 0.0f && value <= 2.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Saturation, D2D1_SATURATION_PROP_SATURATION, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
