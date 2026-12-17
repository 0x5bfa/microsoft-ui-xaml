// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/SplitMenuFlyoutItem.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/SplitMenuFlyoutItemAutomationPeer/SplitMenuFlyoutItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutSubItem.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/MenuFlyoutItemAutomationPeer/MenuFlyoutItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ToggleMenuFlyoutItemAutomationPeer/ToggleMenuFlyoutItemAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Node = Xaml::implementation::UIElement;

    static int32_t menu_index(Xaml::UIElement const& owner, bool position)
    {
        if (!owner) return -1;
        auto value = position ? Automation::AutomationProperties::GetPositionInSet(owner) :
            Automation::AutomationProperties::GetSizeOfSet(owner);
        if (value > 0) return value;
        auto view = Controls::ItemsControl::GetItemsOwner(owner).try_as<Controls::MenuFlyoutPresenter>();
        if (!view) return -1;
        int32_t count{};
        for (auto const& entry : view.Items())
        {
            auto item = entry.try_as<Controls::MenuFlyoutItemBase>();
            if (!item || item.try_as<Controls::MenuFlyoutSeparator>() || item.Visibility() != Xaml::Visibility::Visible) continue;
            ++count;
            if (position && item == owner) return count;
        }
        return position ? -1 : count;
    }

    static hstring item_name(Xaml::UIElement const& owner, hstring const& name)
    {
        if (!name.empty()) return name;
        if (auto item = owner.try_as<Controls::MenuFlyoutItem>()) return item.Text();
        if (auto item = owner.try_as<Controls::MenuFlyoutSubItem>()) return item.Text();
        return {};
    }

    static hstring accelerator(Xaml::UIElement const& owner, hstring const& name)
    {
        if (!name.empty()) return name;
        auto item = owner.try_as<Controls::MenuFlyoutItem>();
        if (!item) return {};
        return AutomationPeer::accelerator_key_override(item.KeyboardAcceleratorTextOverride());
    }

#define WINUI_XAML_MENUFLYOUTPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/MenuFlyoutItemAutomationPeer/MenuFlyoutItemAutomationPeer.cpp"
#undef WINUI_XAML_MENUFLYOUTPEERS

#define WINUI_XAML_MENUFLYOUTPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ToggleMenuFlyoutItemAutomationPeer/ToggleMenuFlyoutItemAutomationPeer.cpp"
#undef WINUI_XAML_MENUFLYOUTPEERS

    using SplitItem = Controls::implementation::SplitMenuFlyoutItem;

#define WINUI_XAML_MENUFLYOUTPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/SplitMenuFlyoutItemAutomationPeer/SplitMenuFlyoutItemAutomationPeer.cpp"
#undef WINUI_XAML_MENUFLYOUTPEERS

    // The submenu peer has no public runtime class or activation factory.
    struct MenuFlyoutSubItemAutomationPeer : implements<MenuFlyoutSubItemAutomationPeer,
        Automation::Provider::IExpandCollapseProvider, FrameworkElementAutomationPeer, no_module_lock>
    {
        explicit MenuFlyoutSubItemAutomationPeer(Controls::MenuFlyoutSubItem const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::MenuItem; }
        hstring GetNameCore() override { return item_name(Owner(), FrameworkElementAutomationPeer::GetNameCore()); }
        int32_t GetPositionInSetCore() override { return menu_index(Owner(), true); }
        int32_t GetSizeOfSetCore() override { return menu_index(Owner(), false); }
        Object GetPatternCore(Pattern const& kind) override
        {
            return kind == Pattern::ExpandCollapse ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(kind);
        }

        void Expand()
        {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            Node::node(Owner()).invoke();
        }

        void Collapse()
        {
            if (auto item = Owner().try_as<Controls::MenuFlyoutSubItem>())
                get_self<Controls::implementation::MenuFlyoutSubItem>(item)->collapse();
        }

        Automation::ExpandCollapseState ExpandCollapseState()
        {
            auto item = Owner().try_as<Controls::MenuFlyoutSubItem>();
            return item && get_self<Controls::implementation::MenuFlyoutSubItem>(item)->expanded() ?
                Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
        }
    };
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_MENUFLYOUTPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutSubItem.cpp"
#undef WINUI_XAML_FROM_MENUFLYOUTPEERS
}
