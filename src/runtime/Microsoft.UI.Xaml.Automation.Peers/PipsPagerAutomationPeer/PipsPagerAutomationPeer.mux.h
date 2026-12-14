// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "Automation.Peers.PipsPagerAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PipsPagerAutomationPeer : PipsPagerAutomationPeerT<PipsPagerAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::ISelectionProvider>
    {
        explicit PipsPagerAutomationPeer(Controls::PipsPager const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Menu; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::PipsPager>()); }
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
        bool CanSelectMultiple() { return false; }
        bool IsSelectionRequired() { return true; }
        com_array<Provider> GetSelection();
    };
}
