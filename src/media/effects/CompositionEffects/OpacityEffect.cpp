// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "OpacityEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    OpacityEffect make_opacity() { return winrt::make<implementation::OpacityEffect>(); }
}
