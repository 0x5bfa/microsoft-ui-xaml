// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "Automation.Peers.NumberBoxAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct NumberBoxAutomationPeer : NumberBoxAutomationPeerT<NumberBoxAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::IRangeValueProvider>
    {
        explicit NumberBoxAutomationPeer(Controls::NumberBox const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::RangeValue) return get_strong().as<Automation::Provider::IRangeValueProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
        hstring GetClassNameCore() override { return L"Microsoft.UI.Xaml.Controls.NumberBox"; }
        Type GetAutomationControlTypeCore() override { return Type::Spinner; }
        hstring GetNameCore() override;
        bool IsReadOnly() { return false; }
        double Minimum() { return Owner().as<Controls::NumberBox>().Minimum(); }
        double Maximum() { return Owner().as<Controls::NumberBox>().Maximum(); }
        double Value() { return Owner().as<Controls::NumberBox>().Value(); }
        double SmallChange() { return Owner().as<Controls::NumberBox>().SmallChange(); }
        double LargeChange() { return Owner().as<Controls::NumberBox>().LargeChange(); }
        using FrameworkElementAutomationPeer::SetValue;
        void SetValue(double value) { Owner().as<Controls::NumberBox>().Value(value); }
    };
}
