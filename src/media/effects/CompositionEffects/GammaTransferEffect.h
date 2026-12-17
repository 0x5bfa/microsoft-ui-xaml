// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.GammaTransferEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct GammaTransferEffect : EffectBase<GammaTransferEffect, GammaTransferEffectT, CLSID_D2D1GammaTransfer, 1, 17>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(RedAmplitude, float, 1.0f, true)
        EFFECT_PROPERTY(RedExponent, float, 1.0f, true)
        EFFECT_PROPERTY(RedOffset, float, 0.0f, true)
        EFFECT_PROPERTY(RedDisable, bool, false, true)
        EFFECT_PROPERTY(GreenAmplitude, float, 1.0f, true)
        EFFECT_PROPERTY(GreenExponent, float, 1.0f, true)
        EFFECT_PROPERTY(GreenOffset, float, 0.0f, true)
        EFFECT_PROPERTY(GreenDisable, bool, false, true)
        EFFECT_PROPERTY(BlueAmplitude, float, 1.0f, true)
        EFFECT_PROPERTY(BlueExponent, float, 1.0f, true)
        EFFECT_PROPERTY(BlueOffset, float, 0.0f, true)
        EFFECT_PROPERTY(BlueDisable, bool, false, true)
        EFFECT_PROPERTY(AlphaAmplitude, float, 1.0f, true)
        EFFECT_PROPERTY(AlphaExponent, float, 1.0f, true)
        EFFECT_PROPERTY(AlphaOffset, float, 0.0f, true)
        EFFECT_PROPERTY(AlphaDisable, bool, false, true)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(RedAmplitude, D2D1_GAMMATRANSFER_PROP_RED_AMPLITUDE, DIRECT),
            EFFECT_MAP(RedExponent, D2D1_GAMMATRANSFER_PROP_RED_EXPONENT, DIRECT),
            EFFECT_MAP(RedOffset, D2D1_GAMMATRANSFER_PROP_RED_OFFSET, DIRECT),
            EFFECT_MAP(RedDisable, D2D1_GAMMATRANSFER_PROP_RED_DISABLE, DIRECT),
            EFFECT_MAP(GreenAmplitude, D2D1_GAMMATRANSFER_PROP_GREEN_AMPLITUDE, DIRECT),
            EFFECT_MAP(GreenExponent, D2D1_GAMMATRANSFER_PROP_GREEN_EXPONENT, DIRECT),
            EFFECT_MAP(GreenOffset, D2D1_GAMMATRANSFER_PROP_GREEN_OFFSET, DIRECT),
            EFFECT_MAP(GreenDisable, D2D1_GAMMATRANSFER_PROP_GREEN_DISABLE, DIRECT),
            EFFECT_MAP(BlueAmplitude, D2D1_GAMMATRANSFER_PROP_BLUE_AMPLITUDE, DIRECT),
            EFFECT_MAP(BlueExponent, D2D1_GAMMATRANSFER_PROP_BLUE_EXPONENT, DIRECT),
            EFFECT_MAP(BlueOffset, D2D1_GAMMATRANSFER_PROP_BLUE_OFFSET, DIRECT),
            EFFECT_MAP(BlueDisable, D2D1_GAMMATRANSFER_PROP_BLUE_DISABLE, DIRECT),
            EFFECT_MAP(AlphaAmplitude, D2D1_GAMMATRANSFER_PROP_ALPHA_AMPLITUDE, DIRECT),
            EFFECT_MAP(AlphaExponent, D2D1_GAMMATRANSFER_PROP_ALPHA_EXPONENT, DIRECT),
            EFFECT_MAP(AlphaOffset, D2D1_GAMMATRANSFER_PROP_ALPHA_OFFSET, DIRECT),
            EFFECT_MAP(AlphaDisable, D2D1_GAMMATRANSFER_PROP_ALPHA_DISABLE, DIRECT),
            EFFECT_MAP(ClampOutput, D2D1_GAMMATRANSFER_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
