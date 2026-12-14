// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Xaml.Controls.h>

namespace mux::runtime::phone
{
    namespace xaml = winrt::Microsoft::UI::Xaml;
    namespace wf = winrt::Windows::Foundation;

    wf::IAsyncOperation<wf::IReference<wf::DateTime>> XamlControlsGetDatePickerSelection(
        xaml::Controls::DatePicker const& source, xaml::FrameworkElement const& target);
    wf::IAsyncOperation<wf::IReference<wf::TimeSpan>> XamlControlsGetTimePickerSelection(
        xaml::Controls::TimePicker const& source, xaml::FrameworkElement const& target);
    wf::IAsyncOperation<int32_t> XamlControlsGetListPickerSelection(xaml::Controls::ComboBox const& source);
}
