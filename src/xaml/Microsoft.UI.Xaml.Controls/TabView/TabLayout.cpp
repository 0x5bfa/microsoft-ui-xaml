// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_TABLAYOUT
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabView.cpp"
#undef WINUI_XAML_FROM_TABLAYOUT
}
