// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "framework/Window/Window.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
#define WINUI_XAML_FROM_WINDOWSIZING
#include "framework/Window/Window.cpp"
#undef WINUI_XAML_FROM_WINDOWSIZING
}
