// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SPLITBUTTON)
    DropDownButton::DropDownButton()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::DropDownButton>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    DropDownButton::Peer DropDownButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::DropDownButtonAutomationPeer(self().as<Controls::DropDownButton>());
    }

    DropDownButton::Visual DropDownButton::default_content()
    {
        auto grid = button_grid();
        Controls::ContentPresenter content;
        content.Name(L"ContentPresenter");
        content.VerticalAlignment(Xaml::VerticalAlignment::Center);
        template_binding(content, Controls::ContentPresenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(content, Controls::ContentPresenter::ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(content, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        grid.Children().Append(content);
        auto icon = chevron();
        icon.Margin({ 12, 0, 2, 0 });
        Controls::Grid::SetColumn(icon, 1);
        grid.Children().Append(icon);
        return grid;
    }

    void DropDownButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (content_changed(*this, key, old, next)) return;
        Button::replaced(key, old, next);
        if (&key != &FlyoutDescriptor) return;
        opened.revoke();
        closed.revoke();
        if (auto value = Flyout())
        {
            auto changed = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get())
                    if (auto flyout = owner->Flyout()) expanded(owner->peer.get(), flyout.IsOpen());
            };
            opened = value.Opened(auto_revoke, changed);
            closed = value.Closed(auto_revoke, changed);
        }
    }
#else
#include "Controls.DropDownButton.factory.g.inl"
#endif
