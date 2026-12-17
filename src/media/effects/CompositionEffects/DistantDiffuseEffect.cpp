// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "DistantDiffuseEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    DistantDiffuseEffect make_distant_diffuse() { return winrt::make<implementation::DistantDiffuseEffect>(); }
}
