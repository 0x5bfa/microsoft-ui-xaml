// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/DatePicker/DatePickerFlyoutPresenter.h"
#include "controls/ListPickerFlyout/ListPickerFlyoutPresenter.h"
#include "controls/PickerFlyout/PickerFlyoutPresenter.h"
#include "controls/Pivot/PivotItem.h"
#include "controls/TimePicker/TimePickerFlyoutPresenter.h"
#include "controls/DatePicker/DatePickerFlyoutPresenterAutomationPeer/DatePickerFlyoutPresenterAutomationPeer.h"
#include "controls/ListPickerFlyout/ListPickerFlyoutPresenterAutomationPeer/ListPickerFlyoutPresenterAutomationPeer.h"
#include "controls/PickerFlyout/PickerFlyoutPresenterAutomationPeer/PickerFlyoutPresenterAutomationPeer.h"
#include "controls/Pivot/PivotItemAutomationPeer/PivotItemAutomationPeer.h"
#include "controls/TimePicker/TimePickerFlyoutPresenterAutomationPeer/TimePickerFlyoutPresenterAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_PRESENTERPEERS
#include "controls/DatePicker/DatePickerFlyoutPresenter.cpp"
#undef WINUI_XAML_PRESENTERPEERS

#define WINUI_XAML_PRESENTERPEERS
#include "controls/TimePicker/TimePickerFlyoutPresenter.cpp"
#undef WINUI_XAML_PRESENTERPEERS

#define WINUI_XAML_PRESENTERPEERS
#include "controls/ListPickerFlyout/ListPickerFlyoutPresenter.cpp"
#undef WINUI_XAML_PRESENTERPEERS

#define WINUI_XAML_PRESENTERPEERS
#include "controls/PickerFlyout/PickerFlyoutPresenter.cpp"
#undef WINUI_XAML_PRESENTERPEERS

#define WINUI_XAML_PRESENTERPEERS
#include "controls/Pivot/PivotItem.cpp"
#undef WINUI_XAML_PRESENTERPEERS
}
