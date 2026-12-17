// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PRESENTERPEERS)
    ListPickerFlyoutPresenter::Peer ListPickerFlyoutPresenter::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::ListPickerFlyoutPresenterAutomationPeer>(self().as<Controls::ListPickerFlyoutPresenter>()).as<Peer>();
    }
#else
#include "Controls.ListPickerFlyoutPresenter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ListPickerFlyoutPresenter::Visual ListPickerFlyoutPresenter::default_content() { return panel.get(); }
}
#endif
