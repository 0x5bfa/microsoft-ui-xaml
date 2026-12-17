// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

#include "Runtime.h"
#include "controls/NavigationView/NavigationView.h"
#include "controls/NavigationView/NavigationViewItem.h"
#include "Controls.NavigationViewTemplateSettings.mux.g.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>
#include <numeric>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

#define WINUI_XAML_FROM_TOPNAVIGATION
#include "controls/NavigationView/NavigationView.cpp"
#undef WINUI_XAML_FROM_TOPNAVIGATION
}
