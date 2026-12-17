// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.BorderEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct BorderEffect : EffectBase<BorderEffect, BorderEffectT, CLSID_D2D1Border, 1, 2>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_PROPERTY(ExtendX, CanvasEdgeBehavior, CanvasEdgeBehavior::Clamp, true)
        EFFECT_PROPERTY(ExtendY, CanvasEdgeBehavior, CanvasEdgeBehavior::Clamp, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(ExtendX, D2D1_BORDER_PROP_EDGE_MODE_X, DIRECT),
            EFFECT_MAP(ExtendY, D2D1_BORDER_PROP_EDGE_MODE_Y, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
