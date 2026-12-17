// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PRESENTERPEERS)
    DatePickerFlyoutPresenter::Peer DatePickerFlyoutPresenter::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::DatePickerFlyoutPresenterAutomationPeer>(self().as<Controls::DatePickerFlyoutPresenter>()).as<Peer>();
    }
#else
#include "Controls.DatePickerFlyoutPresenter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool DatePickerFlyoutPresenter::DefaultIsDefaultShadowEnabled() { return true; }

    DatePickerFlyoutPresenter::Visual DatePickerFlyoutPresenter::default_content() { return panel.get(); }
}
#endif
