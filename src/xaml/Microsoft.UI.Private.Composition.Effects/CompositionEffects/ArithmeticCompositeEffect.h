// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.ArithmeticCompositeEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct ArithmeticCompositeEffect : EffectBase<ArithmeticCompositeEffect, ArithmeticCompositeEffectT, CLSID_D2D1ArithmeticComposite, 2, 2>
    {
        EFFECT_SOURCE(Source1, 0)
        EFFECT_SOURCE(Source2, 1)
        EFFECT_PROPERTY(MultiplyAmount, float, 1.0f, true)
        EFFECT_PROPERTY(Source1Amount, float, 0.0f, true)
        EFFECT_PROPERTY(Source2Amount, float, 0.0f, true)
        EFFECT_PROPERTY(Offset, float, 0.0f, true)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static Object read_coefficients(Self const& effect, Mapping mapping)
        {
            return encode(std::array{ effect.MultiplyAmount(), effect.Source1Amount(),
                effect.Source2Amount(), effect.Offset() }, mapping);
        }

        static constexpr NamedProperty mappings[]{
            EFFECT_READ(MultiplyAmount, D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, VECTORX, coefficients),
            EFFECT_READ(Source1Amount, D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, VECTORY, coefficients),
            EFFECT_READ(Source2Amount, D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, VECTORZ, coefficients),
            EFFECT_READ(Offset, D2D1_ARITHMETICCOMPOSITE_PROP_COEFFICIENTS, VECTORW, coefficients),
            EFFECT_MAP(ClampOutput, D2D1_ARITHMETICCOMPOSITE_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
