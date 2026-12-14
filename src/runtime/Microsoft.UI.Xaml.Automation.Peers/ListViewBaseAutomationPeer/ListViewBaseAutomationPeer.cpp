// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ListViewBaseAutomationPeer/ListViewBaseAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsPresenter/ItemsPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ListViewItemAutomationPeer/ListViewItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ListViewItemDataAutomationPeer/ListViewItemDataAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/GridViewItemAutomationPeer/GridViewItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/GridViewItemDataAutomationPeer/GridViewItemDataAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using ListControl = Controls::implementation::ListViewBase;
    using ListViewOwner = Controls::ListViewBase;

    AutomationPeer::Object ListViewBaseAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::DropTarget) return get_strong().as<Automation::Provider::IDropTargetProvider>();
        auto list = Owner().try_as<ListViewOwner>();
        if (pattern == Pattern::Selection && list && list.SelectionMode() == Controls::ListViewSelectionMode::None)
            return nullptr;
        return SelectorAutomationPeer::GetPatternCore(pattern);
    }

    bool ListViewBaseAutomationPeer::IsOffscreenCore()
    {
        auto list = Owner().try_as<ListViewOwner>();
        if (list && list.SemanticZoomOwner() && !list.IsActiveView()) return true;
        return SelectorAutomationPeer::IsOffscreenCore();
    }

    hstring ListViewBaseAutomationPeer::DropEffect()
    {
        auto list = Owner().try_as<ListViewOwner>();
        return list ? get_self<ListControl>(list)->drop_effect() : hstring{};
    }

    Peers::ItemAutomationPeer ListViewBaseAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
        return Peers::ListViewItemDataAutomationPeer(item, get_strong().as<Peers::ListViewBaseAutomationPeer>());
    }

    collections::IVector<AutomationPeer::Peer> ListViewBaseAutomationPeer::GetChildrenCore()
    {
        auto view = Owner().try_as<ListViewOwner>();
        auto result = single_threaded_vector<Peer>();
        if (!view) return result;
        auto presenter = get_self<ListControl>(view)->items_presenter();
        auto parts = presenter ? get_self<Controls::implementation::ItemsPresenter>(presenter)->children() :
            mux::runtime::Visuals{};
        auto append = [&](Xaml::UIElement const& element)
        {
            if (element && element.Visibility() == Xaml::Visibility::Visible)
                if (auto peer = CreatePeerForElement(element)) result.Append(peer);
        };
        if (parts.size() == 3) append(parts.front());
        auto panel = view.ItemsPanelRoot();
        if (panel && view.IsGrouping())
        {
            for (auto const& child : panel.Children())
                if (child.try_as<Controls::ListViewBaseHeaderItem>()) append(child);
        }
        else if (auto children = SelectorAutomationPeer::GetChildrenCore())
            for (auto const& peer : children) result.Append(peer);
        if (parts.size() == 3) append(parts.back());
        return result;
    }

    struct ListItemPatterns : implements<ListItemPatterns, Automation::Provider::IInvokeProvider, Automation::Provider::IDragProvider>
    {
        ListItemPatterns(ListViewOwner const& list, Xaml::DependencyObject const& row) : view(list), container(row) {}
        ListViewOwner control()
        {
            auto list = view.get();
            if (!list || !container.get() || list.IndexFromContainer(container.get()) < 0)
                throw hresult_error(HRESULT(0x80040201));
            return list;
        }
        void Invoke()
        {
            auto list = control();
            if (!list.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            get_self<ListControl>(list)->activate(list.IndexFromContainer(container.get()), false);
        }
        bool IsGrabbed()
        {
            auto list = control();
            return get_self<ListControl>(list)->grabbed(list.IndexFromContainer(container.get()));
        }
        hstring DropEffect() { return get_self<ListControl>(control())->drop_effect(); }
        com_array<hstring> DropEffects() { return { DropEffect() }; }
        com_array<AutomationPeer::Provider> GetGrabbedItems()
        {
            auto list = control();
            auto source = get_self<ListControl>(list);
            std::vector<AutomationPeer::Provider> providers;
            auto peer = Peers::FrameworkElementAutomationPeer::CreatePeerForElement(list).as<Peers::ItemsControlAutomationPeer>();
            for (int32_t i = 0; i < int32_t(list.Items().Size()); ++i)
                if (source->grabbed(i))
                    if (auto item = peer.CreateItemAutomationPeer(list.Items().GetAt(i)))
                        providers.push_back(get_self<ItemsControlAutomationPeer>(peer)->ProviderFromPeer(item));
            return com_array<AutomationPeer::Provider>(providers.begin(), providers.end());
        }
        weak_ref<ListViewOwner> view;
        weak_ref<Xaml::DependencyObject> container;
    };

    static mux::runtime::Object list_pattern(AutomationPeer::Pattern pattern, Xaml::UIElement const& row)
    {
        if (!row) return nullptr;
        auto list = Controls::ItemsControl::ItemsControlFromItemContainer(row).try_as<ListViewOwner>();
        if (!list) return nullptr;
        if (pattern == AutomationPeer::Pattern::Drag && list.CanDragItems())
            return make_self<ListItemPatterns>(list, row).as<Automation::Provider::IDragProvider>();
        if (pattern == AutomationPeer::Pattern::Invoke)
        {
            auto zoom = list.SemanticZoomOwner();
            if (list.IsItemClickEnabled() || (zoom && zoom.CanChangeViews() && !list.IsZoomedInView()))
                return make_self<ListItemPatterns>(list, row).as<Automation::Provider::IInvokeProvider>();
        }
        return nullptr;
    }

    AutomationPeer::Object ListViewItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (auto result = list_pattern(pattern, Owner())) return result;
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    AutomationPeer::Object ListViewItemDataAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        auto parent = ItemsControlAutomationPeer();
        auto list = parent ? parent.Owner().try_as<ListViewOwner>() : nullptr;
        if (list && pattern == Pattern::SelectionItem && list.SelectionMode() == Controls::ListViewSelectionMode::None)
            return nullptr;
        if (auto result = list_pattern(pattern, owner.get())) return result;
        return SelectorItemAutomationPeer::GetPatternCore(pattern);
    }

    AutomationPeer::Object GridViewItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (auto result = list_pattern(pattern, Owner())) return result;
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    AutomationPeer::Object GridViewItemDataAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        auto parent = ItemsControlAutomationPeer();
        auto list = parent ? parent.Owner().try_as<ListViewOwner>() : nullptr;
        if (list && pattern == Pattern::SelectionItem && list.SelectionMode() == Controls::ListViewSelectionMode::None)
            return nullptr;
        if (auto result = list_pattern(pattern, owner.get())) return result;
        return SelectorItemAutomationPeer::GetPatternCore(pattern);
    }
}
