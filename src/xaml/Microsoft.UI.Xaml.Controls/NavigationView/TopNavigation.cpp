// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItem.h"
#include "Controls.NavigationViewTemplateSettings.mux.g.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>
#include <numeric>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

#define WINUI_XAML_FROM_TOPNAVIGATION
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationView.cpp"
#undef WINUI_XAML_FROM_TOPNAVIGATION
}
