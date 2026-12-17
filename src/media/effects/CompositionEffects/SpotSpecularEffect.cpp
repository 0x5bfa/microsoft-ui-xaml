// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "SpotSpecularEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    SpotSpecularEffect make_spot_specular() { return winrt::make<implementation::SpotSpecularEffect>(); }
}
