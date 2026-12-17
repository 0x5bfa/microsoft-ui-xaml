// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransition.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_TRANSITIONS
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.cpp"
#undef WINUI_XAML_FROM_TRANSITIONS
}
