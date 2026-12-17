// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.LinearTransferEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct LinearTransferEffect : EffectBase<LinearTransferEffect, LinearTransferEffectT, CLSID_D2D1LinearTransfer, 1, 13>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(RedOffset, float, 0.0f, true)
        EFFECT_PROPERTY(RedSlope, float, 1.0f, true)
        EFFECT_PROPERTY(RedDisable, bool, false, true)
        EFFECT_PROPERTY(GreenOffset, float, 0.0f, true)
        EFFECT_PROPERTY(GreenSlope, float, 1.0f, true)
        EFFECT_PROPERTY(GreenDisable, bool, false, true)
        EFFECT_PROPERTY(BlueOffset, float, 0.0f, true)
        EFFECT_PROPERTY(BlueSlope, float, 1.0f, true)
        EFFECT_PROPERTY(BlueDisable, bool, false, true)
        EFFECT_PROPERTY(AlphaOffset, float, 0.0f, true)
        EFFECT_PROPERTY(AlphaSlope, float, 1.0f, true)
        EFFECT_PROPERTY(AlphaDisable, bool, false, true)
        EFFECT_PROPERTY(ClampOutput, bool, false, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(RedOffset, D2D1_LINEARTRANSFER_PROP_RED_Y_INTERCEPT, DIRECT),
            EFFECT_MAP(RedSlope, D2D1_LINEARTRANSFER_PROP_RED_SLOPE, DIRECT),
            EFFECT_MAP(RedDisable, D2D1_LINEARTRANSFER_PROP_RED_DISABLE, DIRECT),
            EFFECT_MAP(GreenOffset, D2D1_LINEARTRANSFER_PROP_GREEN_Y_INTERCEPT, DIRECT),
            EFFECT_MAP(GreenSlope, D2D1_LINEARTRANSFER_PROP_GREEN_SLOPE, DIRECT),
            EFFECT_MAP(GreenDisable, D2D1_LINEARTRANSFER_PROP_GREEN_DISABLE, DIRECT),
            EFFECT_MAP(BlueOffset, D2D1_LINEARTRANSFER_PROP_BLUE_Y_INTERCEPT, DIRECT),
            EFFECT_MAP(BlueSlope, D2D1_LINEARTRANSFER_PROP_BLUE_SLOPE, DIRECT),
            EFFECT_MAP(BlueDisable, D2D1_LINEARTRANSFER_PROP_BLUE_DISABLE, DIRECT),
            EFFECT_MAP(AlphaOffset, D2D1_LINEARTRANSFER_PROP_ALPHA_Y_INTERCEPT, DIRECT),
            EFFECT_MAP(AlphaSlope, D2D1_LINEARTRANSFER_PROP_ALPHA_SLOPE, DIRECT),
            EFFECT_MAP(AlphaDisable, D2D1_LINEARTRANSFER_PROP_ALPHA_DISABLE, DIRECT),
            EFFECT_MAP(ClampOutput, D2D1_LINEARTRANSFER_PROP_CLAMP_OUTPUT, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
