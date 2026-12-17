// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.FlyoutPresenterAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct FlyoutPresenterAutomationPeer : generated::FlyoutPresenterAutomationPeerT<FlyoutPresenterAutomationPeer>
    {
        explicit FlyoutPresenterAutomationPeer(Controls::FlyoutPresenter const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetAutomationIdCore() override;
        hstring GetNameCore() override;
        Object GetPatternCore(Pattern const& pattern) override;

    private:
        Controls::Primitives::FlyoutBase flyout();
    };
}
