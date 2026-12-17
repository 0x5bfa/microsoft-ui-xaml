// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/InfoBar.h"
#include "xaml/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Supply the parts used by InfoBar.xaml when no theme dictionary is installed.
#define WINUI_XAML_FROM_INFOBARTEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/InfoBar.cpp"
#undef WINUI_XAML_FROM_INFOBARTEMPLATE
}
