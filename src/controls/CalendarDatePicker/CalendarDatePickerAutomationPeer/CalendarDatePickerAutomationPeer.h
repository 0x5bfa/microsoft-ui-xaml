// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.CalendarDatePickerAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct CalendarDatePickerAutomationPeer : generated::CalendarDatePickerAutomationPeerT<CalendarDatePickerAutomationPeer>
    {
        explicit CalendarDatePickerAutomationPeer(Controls::CalendarDatePicker const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetLocalizedControlTypeCore() override;
        Object GetPatternCore(Pattern const&) override;
        void Invoke();
        bool IsReadOnly();
        hstring Value();
        void SetValue(hstring const&);
    };
}
