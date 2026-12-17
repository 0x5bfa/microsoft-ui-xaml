// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.ContrastEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct ContrastEffect : EffectBase<ContrastEffect, ContrastEffectT, CLSID_D2D1Contrast, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Contrast, float, 0.0f, value >= -1.0f && value <= 1.0f)
        EFFECT_PROPERTY(ClampSource, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Contrast, D2D1_CONTRAST_PROP_CONTRAST, DIRECT),
            EFFECT_MAP(ClampSource, D2D1_CONTRAST_PROP_CLAMP_INPUT, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
