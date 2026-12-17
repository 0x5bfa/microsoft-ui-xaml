// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "PointDiffuseEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    PointDiffuseEffect make_point_diffuse() { return winrt::make<implementation::PointDiffuseEffect>(); }
}
