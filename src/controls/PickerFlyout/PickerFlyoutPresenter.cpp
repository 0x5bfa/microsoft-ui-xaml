// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PRESENTERPEERS)
    PickerFlyoutPresenter::Peer PickerFlyoutPresenter::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::PickerFlyoutPresenterAutomationPeer>(self().as<Controls::PickerFlyoutPresenter>()).as<Peer>();
    }
#else
#include "Controls.PickerFlyoutPresenter.factory.g.inl"
#endif
