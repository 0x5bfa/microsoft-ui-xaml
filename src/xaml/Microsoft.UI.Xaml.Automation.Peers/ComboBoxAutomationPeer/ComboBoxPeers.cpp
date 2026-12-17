// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ComboBox/ComboBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ComboBox/ComboBoxItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ComboBoxAutomationPeer/ComboBoxAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ComboBoxItemAutomationPeer/ComboBoxItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ComboBoxItemDataAutomationPeer/ComboBoxItemDataAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using ComboImpl = Controls::implementation::ComboBox;
    using RowImpl = Controls::implementation::ComboBoxItem;

#define WINUI_XAML_COMBOBOXPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ComboBoxAutomationPeer/ComboBoxAutomationPeer.cpp"
#undef WINUI_XAML_COMBOBOXPEERS

#define WINUI_XAML_COMBOBOXPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ComboBoxItemAutomationPeer/ComboBoxItemAutomationPeer.cpp"
#undef WINUI_XAML_COMBOBOXPEERS

#define WINUI_XAML_COMBOBOXPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ComboBoxItemDataAutomationPeer/ComboBoxItemDataAutomationPeer.cpp"
#undef WINUI_XAML_COMBOBOXPEERS
}
