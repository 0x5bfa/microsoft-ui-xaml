// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "LinearTransferEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    LinearTransferEffect make_linear_transfer() { return winrt::make<implementation::LinearTransferEffect>(); }
}
