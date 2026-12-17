// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.CompositeStepEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct CompositeStepEffect : EffectBase<CompositeStepEffect, CompositeStepEffectT, CLSID_D2D1Composite, 2, 1>
    {
        EFFECT_SOURCE(Destination, 0)
        EFFECT_SOURCE(Source, 1)
        EFFECT_PROPERTY(Mode, CanvasComposite, CanvasComposite::SourceOver, true)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Mode, D2D1_COMPOSITE_PROP_MODE, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
