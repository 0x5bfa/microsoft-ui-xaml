// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsPresenter/ItemsPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_LISTVIEWVIEWPORT
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.cpp"
#undef WINUI_XAML_FROM_LISTVIEWVIEWPORT
}
