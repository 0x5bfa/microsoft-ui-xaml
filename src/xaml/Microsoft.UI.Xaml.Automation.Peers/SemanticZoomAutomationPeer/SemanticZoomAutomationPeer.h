// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SemanticZoomAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SemanticZoomAutomationPeer : generated::SemanticZoomAutomationPeerT<SemanticZoomAutomationPeer>
    {
        explicit SemanticZoomAutomationPeer(Controls::SemanticZoom const& control) { owner = control; }
        hstring GetClassNameCore() override { return L"SemanticZoom"; }
        Type GetAutomationControlTypeCore() override { return Type::SemanticZoom; }
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::Toggle) return get_strong().as<Automation::Provider::IToggleProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
        Automation::ToggleState ToggleState()
        {
            return view().IsZoomedInViewActive() ? Automation::ToggleState::On : Automation::ToggleState::Off;
        }
        void Toggle()
        {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            view().ToggleActiveView();
        }

    private:
        Controls::SemanticZoom view()
        {
            if (auto control = Owner().try_as<Controls::SemanticZoom>()) return control;
            throw hresult_error(HRESULT(0x80040201));
        }
    };
}
