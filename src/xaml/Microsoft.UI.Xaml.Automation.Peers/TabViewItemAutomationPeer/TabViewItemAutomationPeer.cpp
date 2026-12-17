// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TabViewItemAutomationPeer/TabViewItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AutomationPeer::Object TabViewItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::SelectionItem) return get_strong().as<Automation::Provider::ISelectionItemProvider>();
        if (pattern == Pattern::Drag) return get_strong().as<Automation::Provider::IDragProvider>();
        return ListViewItemAutomationPeer::GetPatternCore(pattern);
    }

    hstring TabViewItemAutomationPeer::GetNameCore()
    {
        auto name = ListViewItemAutomationPeer::GetNameCore();
        if (auto item = Owner().try_as<Controls::TabViewItem>(); name.empty() && item)
            name = mux::runtime::item_text(item.Header());
        return name;
    }

    bool TabViewItemAutomationPeer::IsSelected()
    {
        auto item = Owner().try_as<Controls::TabViewItem>();
        return item && item.IsSelected();
    }

    AutomationPeer::Provider TabViewItemAutomationPeer::SelectionContainer()
    {
        if (auto tab = Owner().try_as<Controls::TabViewItem>())
            if (auto view = get_self<Controls::implementation::TabViewItem>(tab)->view.get())
                if (auto peer = CreatePeerForElement(view)) return ProviderFromPeer(peer);
        return nullptr;
    }

    void TabViewItemAutomationPeer::Select()
    {
        if (auto item = Owner().try_as<Controls::TabViewItem>()) item.IsSelected(true);
    }

    void TabViewItemAutomationPeer::RemoveFromSelection()
    {
        // TabView requires a selection. UIA must select another tab first.
        if (IsSelected()) Select();
    }

    Automation::Provider::IDragProvider TabViewItemAutomationPeer::drag()
    {
        return ListViewItemAutomationPeer::GetPatternCore(Pattern::Drag).try_as<Automation::Provider::IDragProvider>();
    }

    bool TabViewItemAutomationPeer::IsGrabbed()
    {
        auto source = drag();
        return source && source.IsGrabbed();
    }

    hstring TabViewItemAutomationPeer::DropEffect()
    {
        auto source = drag();
        return source ? source.DropEffect() : hstring{};
    }

    com_array<hstring> TabViewItemAutomationPeer::DropEffects()
    {
        auto source = drag();
        return source ? source.DropEffects() : com_array<hstring>{};
    }

    com_array<AutomationPeer::Provider> TabViewItemAutomationPeer::GetGrabbedItems()
    {
        auto source = drag();
        return source ? source.GetGrabbedItems() : com_array<Provider>{};
    }

    TabViewItemAutomationPeer::TabViewItemAutomationPeer(Controls::TabViewItem const& value) : Base(value) {}

    hstring TabViewItemAutomationPeer::GetClassNameCore() { return L"Microsoft.UI.Xaml.Controls.TabViewItem"; }

    TabViewItemAutomationPeer::Type TabViewItemAutomationPeer::GetAutomationControlTypeCore() { return Type::TabItem; }

    void TabViewItemAutomationPeer::AddToSelection() { Select(); }
}
