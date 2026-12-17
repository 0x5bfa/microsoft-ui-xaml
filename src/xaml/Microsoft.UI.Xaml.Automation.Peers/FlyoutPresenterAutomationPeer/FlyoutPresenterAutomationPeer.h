// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.FlyoutPresenterAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct FlyoutPresenterAutomationPeer : generated::FlyoutPresenterAutomationPeerT<FlyoutPresenterAutomationPeer>
    {
        explicit FlyoutPresenterAutomationPeer(Controls::FlyoutPresenter const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        Type GetAutomationControlTypeCore() override { return Type::Pane; }
        hstring GetClassNameCore() override { return L"Flyout"; }
        hstring GetAutomationIdCore() override;
        hstring GetNameCore() override;
        Object GetPatternCore(Pattern const& pattern) override
        {
            return pattern == Pattern::Invoke ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

    private:
        Controls::Primitives::FlyoutBase flyout();
    };
}
