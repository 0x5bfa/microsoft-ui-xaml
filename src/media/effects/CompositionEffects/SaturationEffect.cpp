// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "SaturationEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    SaturationEffect make_saturation() { return winrt::make<implementation::SaturationEffect>(); }
}
