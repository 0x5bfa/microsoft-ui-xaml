// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ContentDialog/ContentDialog.h"
#include "input/ProcessKeyboardAcceleratorEventArgs/ProcessKeyboardAcceleratorEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_CONTENTDIALOGINPUT
#include "controls/ContentDialog/ContentDialog.cpp"
#undef WINUI_XAML_FROM_CONTENTDIALOGINPUT
}
