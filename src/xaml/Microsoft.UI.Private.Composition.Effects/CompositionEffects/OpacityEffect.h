// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.OpacityEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct OpacityEffect : EffectBase<OpacityEffect, OpacityEffectT, CLSID_D2D1Opacity, 1, 1>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(Opacity, float, 1.0f, value >= 0.0f && value <= 1.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Opacity, D2D1_OPACITY_PROP_OPACITY, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
