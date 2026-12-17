// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/BreadcrumbBar/BreadcrumbBarItem.h"
#include "framework/VisualStateManager/VisualState/VisualState.h"
#include "framework/VisualStateManager/VisualStateGroup/VisualStateGroup.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_BREADCRUMBBARITEMTEMPLATE
#include "controls/BreadcrumbBar/BreadcrumbBarItem.cpp"
#undef WINUI_XAML_FROM_BREADCRUMBBARITEMTEMPLATE
}
