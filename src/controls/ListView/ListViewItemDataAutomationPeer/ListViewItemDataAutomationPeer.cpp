// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LISTVIEWBASEAUTOMATIONPEER)
    AutomationPeer::Object ListViewItemDataAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        auto parent = ItemsControlAutomationPeer();
        auto list = parent ? parent.Owner().try_as<ListViewOwner>() : nullptr;
        if (list && pattern == Pattern::SelectionItem && list.SelectionMode() == Controls::ListViewSelectionMode::None)
            return nullptr;
        if (auto result = list_pattern(pattern, owner.get())) return result;
        return SelectorItemAutomationPeer::GetPatternCore(pattern);
    }
#else
#include "Automation.Peers.ListViewItemDataAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ListViewItemDataAutomationPeer::ListViewItemDataAutomationPeer(Object const& item, Peers::ListViewBaseAutomationPeer const& parent)
    {
            initialize_item(item, parent);
        }

    hstring ListViewItemDataAutomationPeer::GetClassNameCore() { return L"ListViewItem"; }

    ListViewItemDataAutomationPeer::Type ListViewItemDataAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }

    void ListViewItemDataAutomationPeer::ScrollIntoView()
    {
            auto parent = ItemsControlAutomationPeer();
            if (!parent || !parent.Owner()) throw hresult_error(HRESULT(0x80040201));
            auto view = parent.Owner().as<Controls::ListViewBase>();
            view.ScrollIntoView(Item());
            view.UpdateLayout();
            attach(view.ContainerFromItem(Item()).try_as<Xaml::UIElement>());
        }

    void ListViewItemDataAutomationPeer::Realize() { ScrollIntoView(); }
}
#endif
