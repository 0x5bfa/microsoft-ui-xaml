// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ITEMPEERS)
    void ItemAutomationPeer::initialize_item(Object const& value, Peers::ItemsControlAutomationPeer const& parent)
    {
        item.set(value);
        itemsPeer = parent;
        explicitParent = parent;
        if (parent)
            if (auto source = parent.Owner().try_as<Controls::ItemsControl>())
                attach(source.ContainerFromItem(value).try_as<Xaml::UIElement>());
    }

    AutomationPeer::Object ItemAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::VirtualizedItem) return get_strong().as<Automation::Provider::IVirtualizedItemProvider>();
        return AutomationPeer::GetPatternCore(kind);
    }

    hstring ItemAutomationPeer::GetNameCore()
    {
        if (owner.get())
            if (auto name = AutomationPeer::GetNameCore(); !name.empty()) return name;
        return mux::runtime::item_text(Item());
    }

    int32_t ItemAutomationPeer::GetPositionInSetCore()
    {
        if (auto parent = itemsPeer.get())
            if (auto value = parent.Owner().try_as<Controls::ItemsControl>())
            {
                uint32_t index{};
                if (value.Items().IndexOf(Item(), index)) return int32_t(index) + 1;
            }
        return -1;
    }

    int32_t ItemAutomationPeer::GetSizeOfSetCore()
    {
        if (auto parent = itemsPeer.get())
            if (auto value = parent.Owner().try_as<Controls::ItemsControl>()) return int32_t(value.Items().Size());
        return -1;
    }

    void ItemAutomationPeer::Realize()
    {
        if (auto parent = itemsPeer.get())
            if (auto value = parent.Owner().try_as<Controls::ItemsControl>())
            {
                value.ApplyTemplate();
                auto element = value.ContainerFromItem(Item()).try_as<Xaml::UIElement>();
                if (element) { attach(element); return; }
            }
        throw hresult_error(HRESULT(0x80040201)); // UIA_E_ELEMENTNOTAVAILABLE
    }
#else
#include "Automation.Peers.ItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ItemAutomationPeer::ItemAutomationPeer(Object const& value, Peers::ItemsControlAutomationPeer const& parent) { initialize_item(value, parent); }

    ItemAutomationPeer::Object ItemAutomationPeer::Item() { return item.get(); }

    Peers::ItemsControlAutomationPeer ItemAutomationPeer::ItemsControlAutomationPeer() { return itemsPeer.get(); }

    ItemAutomationPeer::Type ItemAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }

    void ItemAutomationPeer::attach(Xaml::UIElement const& container) { owner = container; }
}
#endif
