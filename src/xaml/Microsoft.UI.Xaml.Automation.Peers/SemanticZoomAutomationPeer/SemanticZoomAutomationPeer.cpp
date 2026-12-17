// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.SemanticZoomAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    SemanticZoomAutomationPeer::SemanticZoomAutomationPeer(Controls::SemanticZoom const& control) { owner = control; }

    hstring SemanticZoomAutomationPeer::GetClassNameCore() { return L"SemanticZoom"; }

    SemanticZoomAutomationPeer::Type SemanticZoomAutomationPeer::GetAutomationControlTypeCore() { return Type::SemanticZoom; }

    SemanticZoomAutomationPeer::Object SemanticZoomAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            if (pattern == Pattern::Toggle) return get_strong().as<Automation::Provider::IToggleProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

    Automation::ToggleState SemanticZoomAutomationPeer::ToggleState()
    {
            return view().IsZoomedInViewActive() ? Automation::ToggleState::On : Automation::ToggleState::Off;
        }

    void SemanticZoomAutomationPeer::Toggle()
    {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            view().ToggleActiveView();
        }

    Controls::SemanticZoom SemanticZoomAutomationPeer::view()
    {
            if (auto control = Owner().try_as<Controls::SemanticZoom>()) return control;
            throw hresult_error(HRESULT(0x80040201));
        }
}
