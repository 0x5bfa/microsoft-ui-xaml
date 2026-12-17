// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.TemperatureAndTintEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct TemperatureAndTintEffect : EffectBase<TemperatureAndTintEffect, TemperatureAndTintEffectT, CLSID_D2D1TemperatureTint, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Temperature, float, 0.0f, value >= -1.0f && value <= 1.0f)
        EFFECT_PROPERTY(Tint, float, 0.0f, value >= -1.0f && value <= 1.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Temperature, D2D1_TEMPERATUREANDTINT_PROP_TEMPERATURE, DIRECT),
            EFFECT_MAP(Tint, D2D1_TEMPERATUREANDTINT_PROP_TINT, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
