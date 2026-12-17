// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "Automation.Peers.PasswordBoxAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PasswordBoxAutomationPeer : PasswordBoxAutomationPeerT<PasswordBoxAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::IValueProvider>
    {
        explicit PasswordBoxAutomationPeer(Controls::PasswordBox const& value);
        Object GetPatternCore(Pattern const& kind) override;
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        bool IsPasswordCore() override;
        hstring GetAcceleratorKeyCore() override;
        hstring GetNameCore() override;
        hstring GetHelpTextCore() override;
        bool IsReadOnly();
        hstring Value();
        using FrameworkElementAutomationPeer::SetValue;
        void SetValue(hstring const&);
    };
}
