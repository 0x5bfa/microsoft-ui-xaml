// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/hosting/Host.h"
#include "controls/TeachingTip/TeachingTip.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_TEACHINGTIPGEOMETRY
#include "controls/TeachingTip/TeachingTip.cpp"
#undef WINUI_XAML_FROM_TEACHINGTIPGEOMETRY
}
