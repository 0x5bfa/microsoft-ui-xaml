// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelectorPanel/LoopingSelectorPanel.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/PivotHeaderPanel/PivotHeaderPanel.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/PivotPanel/PivotPanel.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_PICKERPANELS
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/PivotHeaderPanel/PivotHeaderPanel.cpp"
#undef WINUI_XAML_PICKERPANELS

#define WINUI_XAML_PICKERPANELS
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/PivotPanel/PivotPanel.cpp"
#undef WINUI_XAML_PICKERPANELS

#define WINUI_XAML_PICKERPANELS
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelectorPanel/LoopingSelectorPanel.cpp"
#undef WINUI_XAML_PICKERPANELS
}
