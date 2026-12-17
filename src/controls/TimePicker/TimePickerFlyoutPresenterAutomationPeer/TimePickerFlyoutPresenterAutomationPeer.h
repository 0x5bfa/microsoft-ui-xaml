// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "framework/ResourceLoader/strings/Strings.h"

#include "Automation.Peers.TimePickerFlyoutPresenterAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TimePickerFlyoutPresenterAutomationPeer : generated::TimePickerFlyoutPresenterAutomationPeerT<TimePickerFlyoutPresenterAutomationPeer>
    {
        explicit TimePickerFlyoutPresenterAutomationPeer(Controls::TimePickerFlyoutPresenter const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetNameCore() override;
        hstring GetClassNameCore() override;
    };
}
