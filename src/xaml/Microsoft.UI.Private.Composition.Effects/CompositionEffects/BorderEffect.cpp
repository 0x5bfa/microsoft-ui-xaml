// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "BorderEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    BorderEffect make_border() { return winrt::make<implementation::BorderEffect>(); }
}
