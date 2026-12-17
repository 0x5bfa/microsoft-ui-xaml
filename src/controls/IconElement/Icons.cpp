// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/AnimatedIcon/AnimatedIconSource.h"
#include "controls/FontIcon/FontIcon.h"
#include "controls/IconSourceElement/IconSourceElement.h"
#include "controls/ImageIcon/ImageIcon.h"
#include "controls/ImageIcon/ImageIconSource.h"
#include "controls/SymbolIcon/SymbolIcon.h"
#include "controls/SymbolIcon/SymbolIconSource.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

#define WINUI_XAML_ICONS
#include "controls/IconElement/IconElement.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "controls/FontIcon/FontIcon.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "controls/SymbolIcon/SymbolIcon.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "controls/ImageIcon/ImageIcon.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "controls/IconSourceElement/IconSourceElement.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "controls/SymbolIcon/SymbolIconSource.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "controls/ImageIcon/ImageIconSource.cpp"
#undef WINUI_XAML_ICONS

#define WINUI_XAML_ICONS
#include "controls/AnimatedIcon/AnimatedIconSource.cpp"
#undef WINUI_XAML_ICONS
}
