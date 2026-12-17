// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedIconSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls/FontIcon/FontIcon.h"
#include "xaml/Microsoft.UI.Xaml.Controls/IconSourceElement/IconSourceElement.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ImageIcon/ImageIcon.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ImageIcon/ImageIconSource.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SymbolIcon/SymbolIcon.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SymbolIcon/SymbolIconSource.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

#define WINUI_XAML_ICONS
#include "xaml/Microsoft.UI.Xaml.Controls/IconElement/IconElement.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "xaml/Microsoft.UI.Xaml.Controls/FontIcon/FontIcon.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "xaml/Microsoft.UI.Xaml.Controls/SymbolIcon/SymbolIcon.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "xaml/Microsoft.UI.Xaml.Controls/ImageIcon/ImageIcon.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "xaml/Microsoft.UI.Xaml.Controls/IconSourceElement/IconSourceElement.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "xaml/Microsoft.UI.Xaml.Controls/SymbolIcon/SymbolIconSource.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "xaml/Microsoft.UI.Xaml.Controls/ImageIcon/ImageIconSource.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "xaml/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedIconSource.cpp"
#undef WINUI_XAML_ICONS
}
