// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "ExposureEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    ExposureEffect make_exposure() { return winrt::make<implementation::ExposureEffect>(); }
}
