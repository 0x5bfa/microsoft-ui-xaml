// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "MonochromaticOverlayPresenter.h"
#include "xaml/Microsoft.UI.Private.Composition.Effects/CompositionEffects/CompositionEffects.h"
#include "xaml/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_OVERLAY
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/MonochromaticOverlayPresenter/MonochromaticOverlayPresenter.cpp"
#undef WINUI_XAML_OVERLAY
}
