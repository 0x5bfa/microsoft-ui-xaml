// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/TeachingTip/TeachingTip.h"
#include "controls/InfoBar/BarResources.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_TEACHINGTIPTEMPLATE
#include "controls/TeachingTip/TeachingTip.cpp"
#undef WINUI_XAML_FROM_TEACHINGTIPTEMPLATE
}
