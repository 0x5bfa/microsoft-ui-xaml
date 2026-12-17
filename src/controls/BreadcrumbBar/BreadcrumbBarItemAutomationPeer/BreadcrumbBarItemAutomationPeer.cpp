// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_BREADCRUMBBARITEM)
    hstring BreadcrumbBarItemAutomationPeer::GetLocalizedControlTypeCore()
    {
        return Controls::implementation::bar_resource(L"BreadcrumbBarItemLocalizedControlType", L"breadcrumb bar item");
    }

    void BreadcrumbBarItemAutomationPeer::Invoke()
    {
        if (auto item = Owner().try_as<Controls::BreadcrumbBarItem>())
            get_self<Controls::implementation::BreadcrumbBarItem>(item)->invoke();
    }
#else
#include "Automation.Peers.BreadcrumbBarItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    BreadcrumbBarItemAutomationPeer::BreadcrumbBarItemAutomationPeer(Controls::BreadcrumbBarItem const& value) { owner = value; }

    BreadcrumbBarItemAutomationPeer::Type BreadcrumbBarItemAutomationPeer::GetAutomationControlTypeCore() { return Type::Button; }

    hstring BreadcrumbBarItemAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::BreadcrumbBarItem>()); }

    BreadcrumbBarItemAutomationPeer::Object BreadcrumbBarItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            return pattern == Pattern::Invoke ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
}
#endif
