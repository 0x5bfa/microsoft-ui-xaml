// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePickerFlyoutPresenter/DatePickerFlyoutPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListPickerFlyoutPresenter/ListPickerFlyoutPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PickerFlyoutPresenter/PickerFlyoutPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PivotItem/PivotItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TimePickerFlyoutPresenter/TimePickerFlyoutPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/DatePickerFlyoutPresenterAutomationPeer/DatePickerFlyoutPresenterAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ListPickerFlyoutPresenterAutomationPeer/ListPickerFlyoutPresenterAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/PickerFlyoutPresenterAutomationPeer/PickerFlyoutPresenterAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/PivotItemAutomationPeer/PivotItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TimePickerFlyoutPresenterAutomationPeer/TimePickerFlyoutPresenterAutomationPeer.mux.h"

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
