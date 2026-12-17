// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/Bubbling.h"
#include "xaml/Microsoft.UI.Xaml/BringIntoViewRequestedEventArgs/BringIntoViewRequestedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using Request = Xaml::BringIntoViewRequestedEventArgs;

#define WINUI_XAML_FROM_BRINGINTOVIEW
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_BRINGINTOVIEW
}
