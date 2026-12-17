// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DOCUMENTPEERS)
    hstring TextBlockAutomationPeer::GetNameCore()
    {
        if (auto label = FrameworkElementAutomationPeer::GetNameCore(); !label.empty()) return label;
        if (auto target = Owner().try_as<Controls::TextBlock>())
        {
            auto text = target;
            if (text) return text.Text();
        }
        return {};
    }
#else
#include "Automation.Peers.TextBlockAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    TextBlockAutomationPeer::TextBlockAutomationPeer(Controls::TextBlock const& value) { owner = value; }

    TextBlockAutomationPeer::Type TextBlockAutomationPeer::GetAutomationControlTypeCore() { return Type::Text; }
}
#endif
