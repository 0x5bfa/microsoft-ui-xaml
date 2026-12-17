// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.InfoBarAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    InfoBarAutomationPeer::InfoBarAutomationPeer(Controls::InfoBar const& value) { owner = value; }

    InfoBarAutomationPeer::Type InfoBarAutomationPeer::GetAutomationControlTypeCore() { return Type::StatusBar; }

    hstring InfoBarAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::InfoBar>()); }

    void InfoBarAutomationPeer::Notify(bool open, Controls::InfoBarSeverity severity, hstring const& text)
    {
            using Severity = Controls::InfoBarSeverity;
            auto processing = severity == Severity::Warning || severity == Severity::Error ?
                AutomationNotificationProcessing::ImportantAll : AutomationNotificationProcessing::CurrentThenMostRecent;
            RaiseNotificationEvent(AutomationNotificationKind::Other, processing, text,
                open ? L"InfoBarOpenedActivityId" : L"InfoBarClosedActivityId");
        }
}
