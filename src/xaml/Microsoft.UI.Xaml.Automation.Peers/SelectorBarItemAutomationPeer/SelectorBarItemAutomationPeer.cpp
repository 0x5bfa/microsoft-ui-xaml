// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SELECTORBARITEM)
    hstring SelectorBarItemAutomationPeer::GetLocalizedControlTypeCore()
    {
        return Controls::implementation::bar_resource(L"SelectorBarItemDefaultControlName", L"SelectorBarItem");
    }

    hstring SelectorBarItemAutomationPeer::GetNameCore()
    {
        if (auto item = Owner().try_as<Controls::SelectorBarItem>())
        {
            if (auto name = Automation::AutomationProperties::GetName(item); !name.empty()) return name;
            if (auto text = item.Text(); !text.empty()) return text;
            if (auto child = child_name(); !child.empty()) return child;
        }
        return GetLocalizedControlTypeCore();
    }
#else
#include "Automation.Peers.SelectorBarItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    SelectorBarItemAutomationPeer::SelectorBarItemAutomationPeer(Controls::SelectorBarItem const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    hstring SelectorBarItemAutomationPeer::GetClassNameCore() { return L"Microsoft.UI.Xaml.Controls.SelectorBarItem"; }
}
#endif
