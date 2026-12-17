// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "GammaTransferEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    GammaTransferEffect make_gamma_transfer() { return winrt::make<implementation::GammaTransferEffect>(); }
}
