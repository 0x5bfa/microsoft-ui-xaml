// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.InfoBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InfoBarAutomationPeer : generated::InfoBarAutomationPeerT<InfoBarAutomationPeer>
    {
        explicit InfoBarAutomationPeer(Controls::InfoBar const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::StatusBar; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::InfoBar>()); }

        void Notify(bool open, Controls::InfoBarSeverity severity, hstring const& text)
        {
            using Severity = Controls::InfoBarSeverity;
            auto processing = severity == Severity::Warning || severity == Severity::Error ?
                AutomationNotificationProcessing::ImportantAll : AutomationNotificationProcessing::CurrentThenMostRecent;
            RaiseNotificationEvent(AutomationNotificationKind::Other, processing, text,
                open ? L"InfoBarOpenedActivityId" : L"InfoBarClosedActivityId");
        }
    };
}
