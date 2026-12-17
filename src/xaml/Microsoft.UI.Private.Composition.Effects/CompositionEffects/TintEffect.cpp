// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "TintEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    TintEffect make_tint() { return winrt::make<implementation::TintEffect>(); }
}
