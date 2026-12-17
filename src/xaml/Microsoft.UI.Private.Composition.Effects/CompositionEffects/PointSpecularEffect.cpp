// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "PointSpecularEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    PointSpecularEffect make_point_specular() { return winrt::make<implementation::PointSpecularEffect>(); }
}
