// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "Automation.Peers.PasswordBoxAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PasswordBoxAutomationPeer : PasswordBoxAutomationPeerT<PasswordBoxAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::IValueProvider>
    {
        explicit PasswordBoxAutomationPeer(Controls::PasswordBox const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
        hstring GetClassNameCore() override { return L"PasswordBox"; }
        Type GetAutomationControlTypeCore() override { return Type::Edit; }
        bool IsPasswordCore() override { return true; }
        hstring GetAcceleratorKeyCore() override;
        hstring GetNameCore() override;
        hstring GetHelpTextCore() override;
        bool IsReadOnly() { return false; }
        hstring Value();
        using FrameworkElementAutomationPeer::SetValue;
        void SetValue(hstring const&);
    };
}
