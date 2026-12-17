// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SELECTORPEERS)
    AutomationPeer::Object SelectorAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
        return ItemsControlAutomationPeer::GetPatternCore(kind);
    }

    Peers::ItemAutomationPeer SelectorAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
        return Peers::SelectorItemAutomationPeer(item, get_strong().as<Peers::SelectorAutomationPeer>());
    }

    bool SelectorAutomationPeer::CanSelectMultiple()
    {
        auto value = Owner().try_as<Selector>();
        return value && get_self<SelectorImpl>(value)->multiple();
    }

    com_array<AutomationPeer::Provider> SelectorAutomationPeer::GetSelection()
    {
        auto value = Owner().try_as<Selector>();
        if (!value) return {};
        auto children = ItemsControlAutomationPeer::GetChildrenCore();
        std::vector<Provider> result;
        for (auto index : get_self<SelectorImpl>(value)->selected_indices())
        {
            if (index >= 0 && uint32_t(index) < children.Size())
                result.push_back(ProviderFromPeer(children.GetAt(index)));
            else if (index == -1 && value.SelectedItem())
                result.push_back(ProviderFromPeer(CreateItemAutomationPeer(value.SelectedItem())));
        }
        return com_array<Provider>(result.begin(), result.end());
    }

    void SelectorAutomationPeer::selection_events(Controls::SelectionChangedEventArgs const& args)
    {
        using Event = Peers::AutomationEvents;
        auto added = args.AddedItems();
        auto removed = args.RemovedItems();
        auto control = Owner().try_as<Selector>();
        if (!control) return;
        bool single = added.Size() == 1 && get_self<SelectorImpl>(control)->selected_indices().size() == 1;
        constexpr uint32_t bulkChildrenLimit = 20;
        if (!single && added.Size() + removed.Size() > bulkChildrenLimit)
        {
            RaiseAutomationEvent(Event::SelectionPatternOnInvalidated);
            return;
        }
        auto emit = [&](Object const& item, Event id)
        {
            if (auto target = CreateItemAutomationPeer(item)) target.RaiseAutomationEvent(id);
        };
        for (auto const& item : added)
            emit(item, single ? Event::SelectionItemPatternOnElementSelected :
                Event::SelectionItemPatternOnElementAddedToSelection);
        if (!single || removed.Size() == 1)
            for (auto const& item : removed) emit(item, Event::SelectionItemPatternOnElementRemovedFromSelection);
    }
#else
#include "Automation.Peers.SelectorAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    SelectorAutomationPeer::SelectorAutomationPeer(Controls::Primitives::Selector const& value) { owner = value; }

    bool SelectorAutomationPeer::IsSelectionRequired() { return false; }
}
#endif
