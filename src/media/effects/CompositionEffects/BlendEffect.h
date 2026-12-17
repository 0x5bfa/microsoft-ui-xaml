// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.BlendEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct BlendEffect : EffectBase<BlendEffect, BlendEffectT, CLSID_D2D1Blend, 2, 1>
    {
        EFFECT_SOURCE(Background, 0)
        EFFECT_SOURCE(Foreground, 1)
        EFFECT_PROPERTY(Mode, BlendEffectMode, BlendEffectMode::Multiply, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Mode, D2D1_BLEND_PROP_MODE, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
