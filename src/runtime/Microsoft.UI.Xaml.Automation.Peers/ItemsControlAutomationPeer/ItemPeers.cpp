// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemsControl.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ItemAutomationPeer/ItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ItemsControlAutomationPeer/ItemsControlAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemsControl::Peer ItemsControl::OnCreateAutomationPeer()
    {
        return Automation::Peers::ItemsControlAutomationPeer(self().as<Controls::ItemsControl>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AutomationPeer::Object ItemsControlAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::ItemContainer) return get_strong().as<Automation::Provider::IItemContainerProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(kind);
    }

    Peers::ItemAutomationPeer ItemsControlAutomationPeer::CreateItemAutomationPeer(Object const& item)
    {
        return overridable().OnCreateItemAutomationPeer(item);
    }

    Peers::ItemAutomationPeer ItemsControlAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
        return Peers::ItemAutomationPeer(item, get_strong().as<Peers::ItemsControlAutomationPeer>());
    }

    collections::IVector<AutomationPeer::Peer> ItemsControlAutomationPeer::GetChildrenCore()
    {
        auto value = Owner().try_as<Controls::ItemsControl>();
        auto result = single_threaded_vector<Peer>();
        if (!value) { children.clear(); return result; }
        auto items = value.Items();
        auto old = std::exchange(children, {});
        for (uint32_t i = 0; i < items.Size(); ++i)
        {
            auto item = items.GetAt(i);
            auto found = std::find_if(old.begin(), old.end(), [&](auto const& cached)
            {
                return cached && cached->get().Item() == item;
            });
            auto peer = found == old.end() ? CreateItemAutomationPeer(item) : (*found)->get();
            if (found != old.end()) found->reset();
            if (!peer) continue;
            auto entry = std::make_unique<mux::runtime::tracker_ref<Peers::ItemAutomationPeer>>(tracking);
            entry->set(peer);
            children.push_back(std::move(entry));
            get_self<ItemAutomationPeer>(peer)->attach(value.ContainerFromIndex(i).try_as<Xaml::UIElement>());
            result.Append(peer);
        }
        return result;
    }

    AutomationPeer::Provider ItemsControlAutomationPeer::FindItemByProperty(Provider const& startAfter,
        Automation::AutomationProperty const& property, Object const& value)
    {
        auto start = PeerFromProvider(startAfter);
        bool search = !start;
        using Id = Automation::AutomationElementIdentifiers;
        for (auto const& peer : GetChildrenCore())
        {
            if (!search) { search = peer == start; continue; }
            if (!property || (property == Id::NameProperty() && mux::runtime::same_item(box_value(peer.GetName()), value)) ||
                (property == Id::AutomationIdProperty() && mux::runtime::same_item(box_value(peer.GetAutomationId()), value)) ||
                (property == Id::ClassNameProperty() && mux::runtime::same_item(box_value(peer.GetClassName()), value)))
                return ProviderFromPeer(peer);
        }
        return nullptr;
    }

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
}
