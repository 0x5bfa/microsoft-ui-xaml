// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ComboBox/ComboBox.h"
#include "controls/ComboBox/ComboBoxItem.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Visible = Xaml::Visibility;

#define WINUI_XAML_FROM_COMBOBOXTEMPLATE
#include "controls/ComboBox/ComboBox.cpp"
#undef WINUI_XAML_FROM_COMBOBOXTEMPLATE

#define WINUI_XAML_COMBOBOXTEMPLATE
#include "controls/ComboBox/ComboBoxItem.cpp"
#undef WINUI_XAML_COMBOBOXTEMPLATE
}
