// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "SpotDiffuseEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    SpotDiffuseEffect make_spot_diffuse() { return winrt::make<implementation::SpotDiffuseEffect>(); }
}
