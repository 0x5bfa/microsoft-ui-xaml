// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SplitMenuFlyoutItem/SplitMenuFlyoutItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SplitMenuFlyoutItemAutomationPeer/SplitMenuFlyoutItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyoutItem/MenuFlyoutItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyoutSubItem/MenuFlyoutSubItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/MenuFlyoutItemAutomationPeer/MenuFlyoutItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ToggleMenuFlyoutItemAutomationPeer/ToggleMenuFlyoutItemAutomationPeer.mux.h"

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
        auto text = item.KeyboardAcceleratorTextOverride();
        std::wstring_view value(text);
        auto first = value.find_first_not_of(L" \t\r\n");
        if (first == value.npos) return {};
        return hstring(value.substr(first, value.find_last_not_of(L" \t\r\n") - first + 1));
    }

    hstring MenuFlyoutItemAutomationPeer::GetNameCore() { return item_name(Owner(), FrameworkElementAutomationPeer::GetNameCore()); }
    hstring MenuFlyoutItemAutomationPeer::GetAcceleratorKeyCore()
    {
        return accelerator(Owner(), FrameworkElementAutomationPeer::GetAcceleratorKeyCore());
    }

    int32_t MenuFlyoutItemAutomationPeer::GetPositionInSetCore() { return menu_index(Owner(), true); }
    int32_t MenuFlyoutItemAutomationPeer::GetSizeOfSetCore() { return menu_index(Owner(), false); }

    void MenuFlyoutItemAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }

    hstring ToggleMenuFlyoutItemAutomationPeer::GetNameCore() { return item_name(Owner(), FrameworkElementAutomationPeer::GetNameCore()); }
    hstring ToggleMenuFlyoutItemAutomationPeer::GetAcceleratorKeyCore()
    {
        return accelerator(Owner(), FrameworkElementAutomationPeer::GetAcceleratorKeyCore());
    }

    int32_t ToggleMenuFlyoutItemAutomationPeer::GetPositionInSetCore() { return menu_index(Owner(), true); }
    int32_t ToggleMenuFlyoutItemAutomationPeer::GetSizeOfSetCore() { return menu_index(Owner(), false); }

    void ToggleMenuFlyoutItemAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }

    Automation::ToggleState ToggleMenuFlyoutItemAutomationPeer::ToggleState()
    {
        return Owner().as<Controls::ToggleMenuFlyoutItem>().IsChecked() ?
            Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    using SplitItem = Controls::implementation::SplitMenuFlyoutItem;

    hstring SplitMenuFlyoutItemAutomationPeer::GetNameCore()
    {
        return item_name(Owner(), FrameworkElementAutomationPeer::GetNameCore());
    }

    hstring SplitMenuFlyoutItemAutomationPeer::GetAcceleratorKeyCore()
    {
        return accelerator(Owner(), FrameworkElementAutomationPeer::GetAcceleratorKeyCore());
    }

    int32_t SplitMenuFlyoutItemAutomationPeer::GetPositionInSetCore() { return menu_index(Owner(), true); }
    int32_t SplitMenuFlyoutItemAutomationPeer::GetSizeOfSetCore() { return menu_index(Owner(), false); }

    SplitMenuFlyoutItemAutomationPeer::Peer SplitMenuFlyoutItemAutomationPeer::primary_peer()
    {
        if (auto item = Owner().try_as<Controls::SplitMenuFlyoutItem>())
            if (auto button = get_self<SplitItem>(item)->primary_button()) return CreatePeerForElement(button);
        return nullptr;
    }

    bool SplitMenuFlyoutItemAutomationPeer::HasKeyboardFocusCore()
    {
        auto button = primary_peer();
        return button && button.HasKeyboardFocus();
    }

    bool SplitMenuFlyoutItemAutomationPeer::IsKeyboardFocusableCore()
    {
        auto button = primary_peer();
        return button && button.IsKeyboardFocusable();
    }

    SplitMenuFlyoutItemAutomationPeer::Peer SplitMenuFlyoutItemAutomationPeer::GetPeerFromPointCore(Point const& point)
    {
        if (auto button = primary_peer())
        {
            button.SetFocus();
            return button;
        }
        return FrameworkElementAutomationPeer::GetPeerFromPointCore(point);
    }

    SplitMenuFlyoutItemAutomationPeer::Rect SplitMenuFlyoutItemAutomationPeer::GetBoundingRectangleCore()
    {
        if (auto button = primary_peer()) return button.GetBoundingRectangle();
        return FrameworkElementAutomationPeer::GetBoundingRectangleCore();
    }

    collections::IVector<SplitMenuFlyoutItemAutomationPeer::Peer> SplitMenuFlyoutItemAutomationPeer::GetChildrenCore()
    {
        auto children = single_threaded_vector<Peer>();
        auto primary = primary_peer();
        for (auto const& child : FrameworkElementAutomationPeer::GetChildrenCore())
            if (child != primary) children.Append(child);
        return children;
    }

    void SplitMenuFlyoutItemAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }

    void SplitMenuFlyoutItemAutomationPeer::Expand()
    {
        if (auto item = Owner().try_as<Controls::SplitMenuFlyoutItem>()) get_self<SplitItem>(item)->expand();
    }

    void SplitMenuFlyoutItemAutomationPeer::Collapse()
    {
        if (auto item = Owner().try_as<Controls::SplitMenuFlyoutItem>()) get_self<SplitItem>(item)->collapse();
    }

    Automation::ExpandCollapseState SplitMenuFlyoutItemAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().try_as<Controls::SplitMenuFlyoutItem>();
        return item && get_self<SplitItem>(item)->expanded() ?
            Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }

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
    MenuFlyoutSubItem::Peer MenuFlyoutSubItem::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::MenuFlyoutSubItemAutomationPeer>(
            self().as<Controls::MenuFlyoutSubItem>()).as<Peer>();
    }
}
