// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ComboBox/ComboBox.h"
#include "controls/ComboBox/ComboBoxTextSubmittedEventArgs.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;
    using Trigger = Controls::ComboBoxSelectionChangedTrigger;

#define WINUI_XAML_FROM_COMBOBOXINPUT
#include "controls/ComboBox/ComboBox.cpp"
#undef WINUI_XAML_FROM_COMBOBOXINPUT
}
