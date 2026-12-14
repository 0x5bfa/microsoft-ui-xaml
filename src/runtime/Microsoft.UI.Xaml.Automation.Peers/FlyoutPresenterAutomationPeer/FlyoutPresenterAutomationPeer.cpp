// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FlyoutPresenterAutomationPeer/FlyoutPresenterAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    Controls::Primitives::FlyoutBase FlyoutPresenterAutomationPeer::flyout()
    {
        if (auto presenter = Owner())
            if (auto host = Xaml::implementation::UIElement::node(presenter).host())
                for (auto const& overlay : host->overlays)
                    if (overlay.presenter == presenter) return overlay.flyout;
        return nullptr;
    }

    hstring FlyoutPresenterAutomationPeer::GetAutomationIdCore()
    {
        auto id = FrameworkElementAutomationPeer::GetAutomationIdCore();
        if (!id.empty()) return id;
        if (auto parent = flyout())
        {
            id = Automation::AutomationProperties::GetAutomationId(parent);
            if (id.empty())
                id = get_self<Controls::Primitives::implementation::FlyoutBase>(parent)->xamlName;
        }
        return id;
    }

    hstring FlyoutPresenterAutomationPeer::GetNameCore()
    {
        if (auto presenter = Owner(); presenter && Automation::AutomationProperties::GetName(presenter).empty())
            if (auto parent = flyout())
                if (auto name = Automation::AutomationProperties::GetName(parent); !name.empty()) return name;
        return FrameworkElementAutomationPeer::GetNameCore();
    }
}
