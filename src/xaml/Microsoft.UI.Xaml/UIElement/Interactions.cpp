// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
#define WINUI_XAML_FROM_INTERACTIONS
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_INTERACTIONS
}
