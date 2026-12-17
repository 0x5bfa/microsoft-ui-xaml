// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/BreadcrumbBar/BreadcrumbBarItem.h"
#include "xaml/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_BREADCRUMBBARITEMTEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls/BreadcrumbBar/BreadcrumbBarItem.cpp"
#undef WINUI_XAML_FROM_BREADCRUMBBARITEMTEMPLATE
}
