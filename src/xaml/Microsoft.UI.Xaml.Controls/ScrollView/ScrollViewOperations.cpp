// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollView/ScrollView.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_SCROLLVIEWOPERATIONS
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollView/ScrollView.cpp"
#undef WINUI_XAML_FROM_SCROLLVIEWOPERATIONS
}
