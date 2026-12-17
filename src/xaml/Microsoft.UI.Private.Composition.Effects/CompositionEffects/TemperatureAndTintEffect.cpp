// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "TemperatureAndTintEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    TemperatureAndTintEffect make_temperature_and_tint() { return winrt::make<implementation::TemperatureAndTintEffect>(); }
}
