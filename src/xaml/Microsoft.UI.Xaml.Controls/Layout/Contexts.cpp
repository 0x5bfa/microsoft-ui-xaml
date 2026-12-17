// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NonVirtualizingLayout/NonVirtualizingLayoutContext.h"
#include "xaml/Microsoft.UI.Xaml.Controls/VirtualizingLayout/VirtualizingLayoutContext.h"
#include "xaml/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_CONTEXTS
#include "xaml/Microsoft.UI.Xaml.Controls/NonVirtualizingLayout/NonVirtualizingLayoutContext.cpp"
#undef WINUI_XAML_CONTEXTS

#define WINUI_XAML_CONTEXTS
#include "xaml/Microsoft.UI.Xaml.Controls/VirtualizingLayout/VirtualizingLayoutContext.cpp"
#undef WINUI_XAML_CONTEXTS
}
