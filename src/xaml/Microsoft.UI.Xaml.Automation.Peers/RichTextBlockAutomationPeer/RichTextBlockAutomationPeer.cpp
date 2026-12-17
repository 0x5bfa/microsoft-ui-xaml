// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DOCUMENTPEERS)
    hstring RichTextBlockAutomationPeer::GetNameCore()
    {
        if (auto label = FrameworkElementAutomationPeer::GetNameCore(); !label.empty()) return label;
        if (auto target = Owner().try_as<Controls::RichTextBlock>())
        {
            auto text = get_self<Controls::implementation::RichTextBlock>(target)->presenter();
            if (text) return text.Text();
        }
        return {};
    }
#else
#include "Automation.Peers.RichTextBlockAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    RichTextBlockAutomationPeer::RichTextBlockAutomationPeer(Controls::RichTextBlock const& value) { owner = value; }

    RichTextBlockAutomationPeer::Type RichTextBlockAutomationPeer::GetAutomationControlTypeCore() { return Type::Text; }
}
#endif
