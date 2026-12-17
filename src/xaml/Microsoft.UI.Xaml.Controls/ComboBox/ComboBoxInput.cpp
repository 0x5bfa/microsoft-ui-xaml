// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ComboBox/ComboBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ComboBox/ComboBoxTextSubmittedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;
    using Trigger = Controls::ComboBoxSelectionChangedTrigger;

#define WINUI_XAML_FROM_COMBOBOXINPUT
#include "xaml/Microsoft.UI.Xaml.Controls/ComboBox/ComboBox.cpp"
#undef WINUI_XAML_FROM_COMBOBOXINPUT
}
