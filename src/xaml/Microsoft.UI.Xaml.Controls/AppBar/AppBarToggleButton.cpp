// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_APPBARBUTTON_1)
    AppBarToggleButton::AppBarToggleButton()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::AppBarToggleButton>())));
    }
#elif defined(WINUI_XAML_APPBARBUTTON_2)
    Object AppBarToggleButton::initial(Property const& key) { return button_default(*this, key); }
#elif defined(WINUI_XAML_APPBARBUTTON_3)
    Xaml::UIElement AppBarToggleButton::default_content() { return button_content(*this); }
#elif defined(WINUI_XAML_APPBARBUTTON_4)
    void AppBarToggleButton::update_state(bool transitions) { button_state(*this, transitions); }
#elif defined(WINUI_XAML_APPBARBUTTON_5)
    double AppBarToggleButton::accelerator_width() { return measure_shortcut(*this); }
#elif defined(WINUI_XAML_APPBARBUTTON_6)
    void AppBarToggleButton::configure(Position position, bool icons, bool toggles, double width,
        std::optional<bool> flyoutLabels)
    {
        configure_item(*this, position, icons, toggles, width, flyoutLabels);
    }
#elif defined(WINUI_XAML_APPBARBUTTON_7)
    void AppBarToggleButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        Toggle::replaced(key, old, next);
        button_change(*this, key, old, next);
        if (&key != &IsCheckedDescriptor) return;
        update_state(true);
        if (auto current = peer.get())
        {
            auto state = [](Object const& value) { return box_value(value ? int32_t(unbox_value<bool>(value)) : 2); };
            current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(), state(old), state(next));
        }
    }
#elif defined(WINUI_XAML_APPBARBUTTON_8)
    void AppBarToggleButton::invoke()
    {
        if (!enabled()) return;
        if (auto close = execute) close();
        Toggle::invoke();
    }
#elif defined(WINUI_XAML_APPBARBUTTON_9)
    AppBarToggleButton::Peer AppBarToggleButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::AppBarToggleButtonAutomationPeer(self().as<Controls::AppBarToggleButton>());
    }
#else
#include "Controls.AppBarToggleButton.factory.g.inl"
#endif
