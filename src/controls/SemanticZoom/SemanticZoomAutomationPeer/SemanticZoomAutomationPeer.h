// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SemanticZoomAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SemanticZoomAutomationPeer : generated::SemanticZoomAutomationPeerT<SemanticZoomAutomationPeer>
    {
        explicit SemanticZoomAutomationPeer(Controls::SemanticZoom const& control);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        Automation::ToggleState ToggleState();
        void Toggle();

    private:
        Controls::SemanticZoom view();
    };
}
