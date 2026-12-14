// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/InkToolbarAutomationPeer/InkToolbarAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    InkToolbarAutomationPeer::InkToolbarAutomationPeer(Controls::InkToolbar const& owner)
    {
        this->owner = owner;
    }

    hstring InkToolbarAutomationPeer::GetClassNameCore()
    {
        return hstring(name_of<Controls::InkToolbar>());
    }

    // Matches the WinUI 2 InkToolbar peer, which reports the bar as a Pane. The default
    // GetChildrenCore already returns the tool/menu buttons, so no override is needed there.
    Automation::Peers::AutomationControlType InkToolbarAutomationPeer::GetAutomationControlTypeCore()
    {
        return Automation::Peers::AutomationControlType::Pane;
    }
}
