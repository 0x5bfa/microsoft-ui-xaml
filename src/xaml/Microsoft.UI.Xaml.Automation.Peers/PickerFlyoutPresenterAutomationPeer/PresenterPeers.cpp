// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/DatePickerFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListPickerFlyout/ListPickerFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/PickerFlyout/PickerFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Pivot/PivotItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TimePicker/TimePickerFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/DatePickerFlyoutPresenterAutomationPeer/DatePickerFlyoutPresenterAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ListPickerFlyoutPresenterAutomationPeer/ListPickerFlyoutPresenterAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PickerFlyoutPresenterAutomationPeer/PickerFlyoutPresenterAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PivotItemAutomationPeer/PivotItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TimePickerFlyoutPresenterAutomationPeer/TimePickerFlyoutPresenterAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_PRESENTERPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/DatePickerFlyoutPresenter.cpp"
#undef WINUI_XAML_PRESENTERPEERS

#define WINUI_XAML_PRESENTERPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/TimePicker/TimePickerFlyoutPresenter.cpp"
#undef WINUI_XAML_PRESENTERPEERS

#define WINUI_XAML_PRESENTERPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/ListPickerFlyout/ListPickerFlyoutPresenter.cpp"
#undef WINUI_XAML_PRESENTERPEERS

#define WINUI_XAML_PRESENTERPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/PickerFlyout/PickerFlyoutPresenter.cpp"
#undef WINUI_XAML_PRESENTERPEERS

#define WINUI_XAML_PRESENTERPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/Pivot/PivotItem.cpp"
#undef WINUI_XAML_PRESENTERPEERS
}
