// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ITEMPEERS)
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
#else
#include "Automation.Peers.ItemsControlAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ItemsControlAutomationPeer::ItemsControlAutomationPeer(Controls::ItemsControl const& value) { owner = value; }

    ItemsControlAutomationPeer::Type ItemsControlAutomationPeer::GetAutomationControlTypeCore() { return Type::List; }
}
#endif
