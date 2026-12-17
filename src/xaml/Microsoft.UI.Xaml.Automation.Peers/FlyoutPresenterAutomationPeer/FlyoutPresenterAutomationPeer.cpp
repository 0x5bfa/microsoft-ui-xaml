// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBase.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FlyoutPresenterAutomationPeer/FlyoutPresenterAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/hosting/Host.h"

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

    FlyoutPresenterAutomationPeer::FlyoutPresenterAutomationPeer(Controls::FlyoutPresenter const& value)
    {
        if (!value) throw hresult_invalid_argument();
        owner = value;
    }

    FlyoutPresenterAutomationPeer::Type FlyoutPresenterAutomationPeer::GetAutomationControlTypeCore() { return Type::Pane; }

    hstring FlyoutPresenterAutomationPeer::GetClassNameCore() { return L"Flyout"; }

    FlyoutPresenterAutomationPeer::Object FlyoutPresenterAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        return pattern == Pattern::Invoke ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }
}
