// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ItemsRepeater/ItemsRepeater.h"
#include "controls/NonVirtualizingLayout/NonVirtualizingLayoutContext.h"
#include "controls/VirtualizingLayout/VirtualizingLayoutContext.h"
#include "core/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_CONTEXTS
#include "controls/NonVirtualizingLayout/NonVirtualizingLayoutContext.cpp"
#undef WINUI_XAML_CONTEXTS

#define WINUI_XAML_CONTEXTS
#include "controls/VirtualizingLayout/VirtualizingLayoutContext.cpp"
#undef WINUI_XAML_CONTEXTS
}
