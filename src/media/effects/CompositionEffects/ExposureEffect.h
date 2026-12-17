// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.ExposureEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct ExposureEffect : EffectBase<ExposureEffect, ExposureEffectT, CLSID_D2D1Exposure, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Exposure, float, 0.0f, value >= -2.0f && value <= 2.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Exposure, D2D1_EXPOSURE_PROP_EXPOSURE_VALUE, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
