// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/LoopingSelector/LoopingSelectorPanel/LoopingSelectorPanel.h"
#include "controls/Pivot/PivotHeaderPanel/PivotHeaderPanel.h"
#include "controls/Pivot/PivotPanel/PivotPanel.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_PICKERPANELS
#include "controls/Pivot/PivotHeaderPanel/PivotHeaderPanel.cpp"
#undef WINUI_XAML_PICKERPANELS

#define WINUI_XAML_PICKERPANELS
#include "controls/Pivot/PivotPanel/PivotPanel.cpp"
#undef WINUI_XAML_PICKERPANELS

#define WINUI_XAML_PICKERPANELS
#include "controls/LoopingSelector/LoopingSelectorPanel/LoopingSelectorPanel.cpp"
#undef WINUI_XAML_PICKERPANELS
}
