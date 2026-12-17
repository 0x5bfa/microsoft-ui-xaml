// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SPLITBUTTON)
    ToggleSplitButton::ToggleSplitButton()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::ToggleSplitButton>())));
    }

    ToggleSplitButton::Peer ToggleSplitButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::ToggleSplitButtonAutomationPeer(self().as<Controls::ToggleSplitButton>());
    }

    void ToggleSplitButton::primary_click()
    {
        IsChecked(!IsChecked());
        SplitButton::primary_click();
    }

    void ToggleSplitButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        SplitButton::replaced(key, old, next);
        if (&key != &IsCheckedDescriptor) return;
        if (hasLoaded)
        {
            using Handler = TypedEventHandler<Controls::ToggleSplitButton, Controls::ToggleSplitButtonIsCheckedChangedEventArgs>;
            raise<Handler>(L"Microsoft.UI.Xaml.Controls.ToggleSplitButton.IsCheckedChanged",
                self().as<Controls::ToggleSplitButton>(), make<ToggleSplitButtonIsCheckedChangedEventArgs>());
            if (auto current = peer.get())
                current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(),
                    box_value(int32_t(unbox_value<bool>(old))), box_value(int32_t(unbox_value<bool>(next))));
        }
        update_state(true);
    }
#else
#include "Controls.ToggleSplitButton.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool ToggleSplitButton::checked() { return IsChecked(); }
}
#endif
