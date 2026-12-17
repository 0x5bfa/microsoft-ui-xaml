// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PRESENTERPEERS)
    TimePickerFlyoutPresenter::Peer TimePickerFlyoutPresenter::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::TimePickerFlyoutPresenterAutomationPeer>(self().as<Controls::TimePickerFlyoutPresenter>()).as<Peer>();
    }
#else
#include "Controls.TimePickerFlyoutPresenter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool TimePickerFlyoutPresenter::DefaultIsDefaultShadowEnabled() { return true; }

    TimePickerFlyoutPresenter::Visual TimePickerFlyoutPresenter::default_content() { return panel.get(); }
}
#endif
