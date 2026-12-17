// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/TabView/TabView.h"
#include "controls/InfoBar/BarResources.h"
#include "controls/TabView/TabViewItem.h"
#include "controls/ListViewBase/ListViewBase.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_TABLAYOUT
#include "controls/TabView/TabView.cpp"
#undef WINUI_XAML_FROM_TABLAYOUT
}
