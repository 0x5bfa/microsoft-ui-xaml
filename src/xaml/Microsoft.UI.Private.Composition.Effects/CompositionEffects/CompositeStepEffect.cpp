// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "CompositeStepEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    CompositeStepEffect make_composite_step() { return winrt::make<implementation::CompositeStepEffect>(); }
}
