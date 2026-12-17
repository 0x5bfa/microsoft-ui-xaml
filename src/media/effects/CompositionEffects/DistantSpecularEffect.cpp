// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "DistantSpecularEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    DistantSpecularEffect make_distant_specular() { return winrt::make<implementation::DistantSpecularEffect>(); }
}
