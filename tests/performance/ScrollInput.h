// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Workload.h"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

void scroll_input(HWND window, std::wstring const& input, bool horizontal,
    winrt::Microsoft::UI::Xaml::FrameworkElement const& root,
    winrt::Microsoft::UI::Xaml::Controls::ScrollViewer const& viewer,
    winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Foundation::IInspectable> const& row);
