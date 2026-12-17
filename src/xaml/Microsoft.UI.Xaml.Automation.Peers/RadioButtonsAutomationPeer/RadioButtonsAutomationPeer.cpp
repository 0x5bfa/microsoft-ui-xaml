// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_RADIOBUTTONS)
    hstring RadioButtonsAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (auto group = Owner().try_as<Controls::RadioButtons>(); name.empty() && group)
            name = mux::runtime::item_text(group.Header());
        return name;
    }
#else
#include "Automation.Peers.RadioButtonsAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    RadioButtonsAutomationPeer::RadioButtonsAutomationPeer(Controls::RadioButtons const& value) { owner = value; }

    RadioButtonsAutomationPeer::Type RadioButtonsAutomationPeer::GetAutomationControlTypeCore() { return Type::Group; }

    hstring RadioButtonsAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::RadioButtons>()); }
}
#endif
