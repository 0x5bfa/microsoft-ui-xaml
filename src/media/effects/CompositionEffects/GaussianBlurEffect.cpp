// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "GaussianBlurEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    GaussianBlurEffect make_gaussian_blur() { return winrt::make<implementation::GaussianBlurEffect>(); }
}
