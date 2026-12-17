// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "ContrastEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    ContrastEffect make_contrast() { return winrt::make<implementation::ContrastEffect>(); }
}
