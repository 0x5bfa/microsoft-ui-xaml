// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"

#include "Automation.Peers.ListPickerFlyoutPresenterAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListPickerFlyoutPresenterAutomationPeer : generated::ListPickerFlyoutPresenterAutomationPeerT<ListPickerFlyoutPresenterAutomationPeer>
    {
        explicit ListPickerFlyoutPresenterAutomationPeer(Controls::ListPickerFlyoutPresenter const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetNameCore() override;
        hstring GetClassNameCore() override;
    };
}
