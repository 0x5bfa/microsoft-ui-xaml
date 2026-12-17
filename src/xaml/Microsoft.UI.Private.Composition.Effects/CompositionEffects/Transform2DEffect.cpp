// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "Transform2DEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    Transform2DEffect make_transform_2d() { return winrt::make<implementation::Transform2DEffect>(); }
}
