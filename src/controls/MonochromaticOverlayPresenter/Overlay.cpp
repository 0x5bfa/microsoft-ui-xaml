// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "MonochromaticOverlayPresenter.h"
#include "media/effects/CompositionEffects/CompositionEffects.h"
#include "xaml/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_OVERLAY
#include "controls/MonochromaticOverlayPresenter/MonochromaticOverlayPresenter.cpp"
#undef WINUI_XAML_OVERLAY
}
