// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ListViewBase/ListViewBase.h"
#include "controls/ItemsPresenter/ItemsPresenter.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_LISTVIEWVIEWPORT
#include "controls/ListViewBase/ListViewBase.cpp"
#undef WINUI_XAML_FROM_LISTVIEWVIEWPORT
}
