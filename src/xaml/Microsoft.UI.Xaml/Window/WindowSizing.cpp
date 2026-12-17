// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Window/Window.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
#define WINUI_XAML_FROM_WINDOWSIZING
#include "xaml/Microsoft.UI.Xaml/Window/Window.cpp"
#undef WINUI_XAML_FROM_WINDOWSIZING
}
