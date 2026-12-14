// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/Selector/Selector.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SelectorAutomationPeer/SelectorAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SelectorItemAutomationPeer/SelectorItemAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    Selector::Peer Selector::OnCreateAutomationPeer()
    {
        return Automation::Peers::SelectorAutomationPeer(self().as<Primitives::Selector>());
    }

    void Selector::notify_automation(Controls::SelectionChangedEventArgs const& args)
    {
        using namespace Automation::Peers;
        using Event = AutomationEvents;
        if (!AutomationPeer::ListenerExists(Event::SelectionPatternOnInvalidated) &&
            !AutomationPeer::ListenerExists(Event::SelectionItemPatternOnElementSelected) &&
            !AutomationPeer::ListenerExists(Event::SelectionItemPatternOnElementAddedToSelection) &&
            !AutomationPeer::ListenerExists(Event::SelectionItemPatternOnElementRemovedFromSelection)) return;
        auto current = FrameworkElementAutomationPeer::CreatePeerForElement(self()).try_as<SelectorAutomationPeer>();
        if (current) get_self<Automation::Peers::implementation::SelectorAutomationPeer>(current)->selection_events(args);
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Selector = Controls::Primitives::Selector;
    using SelectorImpl = Controls::Primitives::implementation::Selector;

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

    AutomationPeer::Object SelectorItemAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::SelectionItem) return get_strong().as<Automation::Provider::ISelectionItemProvider>();
        if (kind == Pattern::ScrollItem) return get_strong().try_as<Automation::Provider::IScrollItemProvider>();
        return ItemAutomationPeer::GetPatternCore(kind);
    }

    bool SelectorItemAutomationPeer::IsEnabledCore()
    {
        auto parent = ItemsControlAutomationPeer();
        return parent && parent.IsEnabled() && (!owner.get() || ItemAutomationPeer::IsEnabledCore());
    }

    Selector SelectorItemAutomationPeer::selector()
    {
        auto parent = ItemsControlAutomationPeer();
        if (!parent || !parent.Owner()) throw hresult_error(HRESULT(0x80040201)); // UIA_E_ELEMENTNOTAVAILABLE
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200)); // UIA_E_ELEMENTNOTENABLED
        auto control = parent.Owner().try_as<Selector>();
        if (!control) throw hresult_illegal_method_call();
        return control;
    }

    int32_t SelectorItemAutomationPeer::item_index(Selector const& control)
    {
        if (auto container = owner.get())
        {
            auto index = control.IndexFromContainer(container);
            if (index >= 0) return index;
        }
        return get_self<SelectorImpl>(control)->index_of(Item());
    }

    int32_t SelectorItemAutomationPeer::GetPositionInSetCore()
    {
        auto parent = ItemsControlAutomationPeer();
        if (!parent) return -1;
        auto control = parent.Owner().try_as<Selector>();
        auto index = control ? item_index(control) : -1;
        return index < 0 ? -1 : index + 1;
    }

    AutomationPeer::Provider SelectorItemAutomationPeer::SelectionContainer()
    {
        return ProviderFromPeer(ItemsControlAutomationPeer());
    }

    bool SelectorItemAutomationPeer::IsSelected()
    {
        auto control = selector();
        auto index = item_index(control);
        return index < 0 ? control.SelectedItem() == Item() : get_self<SelectorImpl>(control)->selected(index);
    }

    void SelectorItemAutomationPeer::Select()
    {
        auto control = selector();
        auto index = item_index(control);
        if (index < 0) throw hresult_error(HRESULT(0x80040201));
        get_self<SelectorImpl>(control)->select_only(index);
    }

    void SelectorItemAutomationPeer::AddToSelection()
    {
        auto control = selector();
        auto index = item_index(control);
        if (index < 0) throw hresult_error(HRESULT(0x80040201));
        get_self<SelectorImpl>(control)->set_selected(index, true);
    }

    void SelectorItemAutomationPeer::RemoveFromSelection()
    {
        // ComboBox does not allow UI Automation to deselect the current item.
        auto provider = ItemsControlAutomationPeer().try_as<Automation::Provider::ISelectionProvider>();
        if (provider && provider.IsSelectionRequired() && !provider.CanSelectMultiple()) return;
        auto control = selector();
        auto index = item_index(control);
        if (index < 0) throw hresult_error(HRESULT(0x80040201));
        get_self<SelectorImpl>(control)->set_selected(index, false);
    }

    void SelectorItemAutomationPeer::scroll_into_view()
    {
        auto control = selector();
        ItemAutomationPeer::Realize();
        get_self<SelectorImpl>(control)->scroll_to(item_index(control));
    }
}
