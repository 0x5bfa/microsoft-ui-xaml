// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COMBOBOXTEMPLATE)
    void ComboBoxItem::OnPointerEntered(Input::PointerRoutedEventArgs const& args)
    {
        touch = args.GetCurrentPoint(self()).PointerDeviceType() == UI::Input::PointerDeviceType::Touch;
        SelectorItem::OnPointerEntered(args);
    }

    void ComboBoxItem::update_state(bool transitions)
    {
        SelectorItem::update_state(transitions);
        if (!Template()) return;
        auto control = self().as<Controls::Control>();
        if (!touch || !Xaml::VisualStateManager::GoToState(control, L"TouchInputMode", transitions))
            Xaml::VisualStateManager::GoToState(control, L"InputModeDefault", transitions);
    }
#else
#include "Controls.ComboBoxItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ComboBoxItem::Peer ComboBoxItem::OnCreateAutomationPeer()
    {
            return Automation::Peers::ComboBoxItemAutomationPeer(self().as<Controls::ComboBoxItem>());
        }

    Controls::ComboBox ComboBoxItem::parent_combo() { return selector.get().try_as<Controls::ComboBox>(); }
}
#endif
