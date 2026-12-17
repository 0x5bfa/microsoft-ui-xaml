// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DOCUMENTPEERS)
    hstring RichTextBlockOverflowAutomationPeer::GetNameCore()
    {
        if (auto label = FrameworkElementAutomationPeer::GetNameCore(); !label.empty()) return label;
        if (auto target = Owner().try_as<Controls::RichTextBlockOverflow>())
        {
            auto text = get_self<Controls::implementation::RichTextBlockOverflow>(target)->body.get();
            if (text) return text.Text();
        }
        return {};
    }
#else
#include "Automation.Peers.RichTextBlockOverflowAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    RichTextBlockOverflowAutomationPeer::RichTextBlockOverflowAutomationPeer(Controls::RichTextBlockOverflow const& value) { owner = value; }

    RichTextBlockOverflowAutomationPeer::Type RichTextBlockOverflowAutomationPeer::GetAutomationControlTypeCore() { return Type::Text; }
}
#endif
