// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "InvertEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    InvertEffect make_invert() { return winrt::make<implementation::InvertEffect>(); }
}
