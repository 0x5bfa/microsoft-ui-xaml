// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/diagnostics/MUXControlsTestHooks/ControlTrace.h"
#include "controls/ScrollView/ScrollView.h"
#include "controls/ScrollPresenter/ScrollPresenter.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_SCROLLVIEWOPERATIONS
#include "controls/ScrollView/ScrollView.cpp"
#undef WINUI_XAML_FROM_SCROLLVIEWOPERATIONS
}
