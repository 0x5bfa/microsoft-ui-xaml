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
    DatePickerFlyoutPresenter::Peer DatePickerFlyoutPresenter::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::DatePickerFlyoutPresenterAutomationPeer>(self().as<Controls::DatePickerFlyoutPresenter>()).as<Peer>();
    }

    TimePickerFlyoutPresenter::Peer TimePickerFlyoutPresenter::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::TimePickerFlyoutPresenterAutomationPeer>(self().as<Controls::TimePickerFlyoutPresenter>()).as<Peer>();
    }

    ListPickerFlyoutPresenter::Peer ListPickerFlyoutPresenter::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::ListPickerFlyoutPresenterAutomationPeer>(self().as<Controls::ListPickerFlyoutPresenter>()).as<Peer>();
    }

    PickerFlyoutPresenter::Peer PickerFlyoutPresenter::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::PickerFlyoutPresenterAutomationPeer>(self().as<Controls::PickerFlyoutPresenter>()).as<Peer>();
    }

    PivotItem::Peer PivotItem::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::PivotItemAutomationPeer>(self().as<Controls::PivotItem>()).as<Peer>();
    }
}
