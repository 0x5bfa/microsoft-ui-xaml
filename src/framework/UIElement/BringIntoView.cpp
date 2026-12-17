// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "framework/UIElement/UIElement.h"
#include "framework/UIElement/Bubbling.h"
#include "framework/UIElement/BringIntoViewRequestedEventArgs/BringIntoViewRequestedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    using Request = Xaml::BringIntoViewRequestedEventArgs;

#define WINUI_XAML_FROM_BRINGINTOVIEW
#include "framework/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_BRINGINTOVIEW
}
