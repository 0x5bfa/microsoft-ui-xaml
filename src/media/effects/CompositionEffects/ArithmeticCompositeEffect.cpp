// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "ArithmeticCompositeEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    ArithmeticCompositeEffect make_arithmetic_composite() { return winrt::make<implementation::ArithmeticCompositeEffect>(); }
}
