// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ComboBox/ComboBox.h"
#include "controls/ComboBox/ComboBoxItem.h"
#include "controls/ItemsControl/ItemValues.h"
#include "controls/ComboBox/ComboBoxAutomationPeer/ComboBoxAutomationPeer.h"
#include "controls/ComboBox/ComboBoxItemAutomationPeer/ComboBoxItemAutomationPeer.h"
#include "controls/ComboBox/ComboBoxItemDataAutomationPeer/ComboBoxItemDataAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using ComboImpl = Controls::implementation::ComboBox;
    using RowImpl = Controls::implementation::ComboBoxItem;

#define WINUI_XAML_COMBOBOXPEERS
#include "controls/ComboBox/ComboBoxAutomationPeer/ComboBoxAutomationPeer.cpp"
#undef WINUI_XAML_COMBOBOXPEERS

#define WINUI_XAML_COMBOBOXPEERS
#include "controls/ComboBox/ComboBoxItemAutomationPeer/ComboBoxItemAutomationPeer.cpp"
#undef WINUI_XAML_COMBOBOXPEERS

#define WINUI_XAML_COMBOBOXPEERS
#include "controls/ComboBox/ComboBoxItemDataAutomationPeer/ComboBoxItemDataAutomationPeer.cpp"
#undef WINUI_XAML_COMBOBOXPEERS
}
