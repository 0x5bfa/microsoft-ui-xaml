// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/InfoBar/InfoBar.h"
#include "framework/VisualStateManager/VisualState/VisualState.h"
#include "framework/VisualStateManager/VisualStateGroup/VisualStateGroup.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Supply the parts used by InfoBar.xaml when no theme dictionary is installed.
#define WINUI_XAML_FROM_INFOBARTEMPLATE
#include "controls/InfoBar/InfoBar.cpp"
#undef WINUI_XAML_FROM_INFOBARTEMPLATE
}
