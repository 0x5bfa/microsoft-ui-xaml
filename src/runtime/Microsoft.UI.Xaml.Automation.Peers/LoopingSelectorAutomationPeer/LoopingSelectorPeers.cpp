// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelector/LoopingSelector.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelectorItem/LoopingSelectorItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/LoopingSelectorAutomationPeer/LoopingSelectorAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/LoopingSelectorItemAutomationPeer/LoopingSelectorItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/LoopingSelectorItemDataAutomationPeer/LoopingSelectorItemDataAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    LoopingSelector::Peer LoopingSelector::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::LoopingSelectorAutomationPeer>(
            self().as<Primitives::LoopingSelector>()).as<Peer>();
    }

    LoopingSelectorItem::Peer LoopingSelectorItem::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::LoopingSelectorItemAutomationPeer>(
            self().as<Primitives::LoopingSelectorItem>()).as<Peer>();
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Selector = Controls::Primitives::LoopingSelector;
    using Row = Controls::Primitives::LoopingSelectorItem;
    using RowImpl = Controls::Primitives::implementation::LoopingSelectorItem;
    using Node = Xaml::implementation::UIElement;

    AutomationPeer::Object LoopingSelectorAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
        if (kind == Pattern::Scroll) return get_strong().as<Automation::Provider::IScrollProvider>();
        if (kind == Pattern::ItemContainer) return get_strong().as<Automation::Provider::IItemContainerProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(kind);
    }

    com_array<AutomationPeer::Provider> LoopingSelectorAutomationPeer::GetSelection()
    {
        auto index = Owner().as<Controls::Primitives::LoopingSelector>().SelectedIndex();
        auto children = GetChildrenCore();
        if (index < 0 || uint32_t(index) >= children.Size()) return {};
        return { ProviderFromPeer(children.GetAt(index)) };
    }

    bool LoopingSelectorAutomationPeer::VerticallyScrollable()
    {
        auto control = Owner().as<Controls::Primitives::LoopingSelector>();
        return control.Items() && control.Items().Size() > 1;
    }

    double LoopingSelectorAutomationPeer::VerticalViewSize()
    {
        return VerticallyScrollable() ? 100.0 / Owner().as<Controls::Primitives::LoopingSelector>().Items().Size() : 100.0;
    }

    double LoopingSelectorAutomationPeer::VerticalScrollPercent()
    {
        auto control = Owner().as<Controls::Primitives::LoopingSelector>();
        return VerticallyScrollable() ? control.SelectedIndex() * 100.0 / (control.Items().Size() - 1) : -1;
    }

    void LoopingSelectorAutomationPeer::Scroll(Automation::ScrollAmount horizontal, Automation::ScrollAmount vertical)
    {
        using Amount = Automation::ScrollAmount;
        if (horizontal != Amount::NoAmount) throw hresult_invalid_argument();
        if (vertical == Amount::NoAmount) return;
        if (!VerticallyScrollable()) throw hresult_illegal_method_call();
        auto control = Owner().as<Controls::Primitives::LoopingSelector>();
        auto index = control.SelectedIndex();
        auto count = int32_t(control.Items().Size());
        switch (vertical)
        {
        case Amount::SmallIncrement: case Amount::LargeIncrement: ++index; break;
        case Amount::SmallDecrement: case Amount::LargeDecrement: --index; break;
        default: throw hresult_invalid_argument();
        }
        if (control.ShouldLoop()) index = (index + count) % count;
        control.SelectedIndex(std::clamp(index, 0, count - 1));
    }

    void LoopingSelectorAutomationPeer::SetScrollPercent(double horizontal, double vertical)
    {
        if (horizontal != -1) throw hresult_invalid_argument();
        if (vertical == -1) return;
        if (!std::isfinite(vertical) || vertical < 0 || vertical > 100) throw hresult_invalid_argument();
        if (!VerticallyScrollable()) throw hresult_illegal_method_call();
        auto control = Owner().as<Controls::Primitives::LoopingSelector>();
        control.SelectedIndex(int32_t(std::round((control.Items().Size() - 1) * vertical / 100.0)));
    }

    collections::IVector<AutomationPeer::Peer> LoopingSelectorAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        auto control = Owner().as<Selector>();
        auto items = control.Items();
        auto count = items ? items.Size() : 0;
        entries.resize(count);
        for (uint32_t i = 0; i < count; ++i)
        {
            auto item = items.GetAt(i);
            auto& entry = entries[i];
            if (!entry) entry = std::make_unique<mux::runtime::tracker_ref<Peer>>(tracking);
            auto peer = entry->get();
            if (!peer || get_self<LoopingSelectorItemDataAutomationPeer>(
                peer.as<Peers::LoopingSelectorItemDataAutomationPeer>())->item.get() != item)
            {
                peer = make_self<LoopingSelectorItemDataAutomationPeer>(get_strong().as<Peer>(), i, item).as<Peer>();
                entry->set(peer);
            }
            result.Append(peer);
        }
        return result;
    }

    AutomationPeer::Provider LoopingSelectorAutomationPeer::FindItemByProperty(Provider const& startAfter,
        Automation::AutomationProperty const& property, Object const& value)
    {
        auto start = PeerFromProvider(startAfter);
        bool search = !start;
        for (auto const& peer : GetChildrenCore())
        {
            if (!search) { search = peer == start; continue; }
            if (!property || (property == Automation::AutomationElementIdentifiers::NameProperty() &&
                mux::runtime::same_item(box_value(peer.GetName()), value))) return ProviderFromPeer(peer);
        }
        return nullptr;
    }

    LoopingSelectorItemDataAutomationPeer::LoopingSelectorItemDataAutomationPeer(
        Peer const& parent, int32_t index, Object const& data) : position(index)
    {
        explicitParent = parent;
        owner = parent.as<Peers::LoopingSelectorAutomationPeer>().Owner();
        item.set(data);
    }

    void LoopingSelectorItemDataAutomationPeer::Realize()
    {
        auto control = owner.get().try_as<Selector>();
        if (!control || !control.Items() || uint32_t(position) >= control.Items().Size() ||
            control.Items().GetAt(position) != item.get()) throw hresult_error(HRESULT(0x80040201));
        control.ApplyTemplate();
        control.SelectedIndex(position);
    }

    hstring LoopingSelectorItemDataAutomationPeer::GetNameCore() { return mux::runtime::item_text(item.get()); }

    int32_t LoopingSelectorItemDataAutomationPeer::GetSizeOfSetCore()
    {
        auto control = owner.get().try_as<Selector>();
        return control && control.Items() ? int32_t(control.Items().Size()) : 0;
    }

    AutomationPeer::Object LoopingSelectorItemDataAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::VirtualizedItem) return get_strong().as<Automation::Provider::IVirtualizedItemProvider>();
        if (auto control = owner.get(); control && (kind == Pattern::SelectionItem || kind == Pattern::ScrollItem))
        {
            for (auto const& view : Node::node(control).children())
                for (auto const& child : Node::node(view).children())
                    if (auto row = child.try_as<Row>(); row && get_self<RowImpl>(row)->index == position)
                        return FrameworkElementAutomationPeer::CreatePeerForElement(row).GetPattern(kind);
        }
        return AutomationPeer::GetPatternCore(kind);
    }

    AutomationPeer::Object LoopingSelectorItemAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::SelectionItem) return get_strong().as<Automation::Provider::ISelectionItemProvider>();
        if (kind == Pattern::ScrollItem) return get_strong().as<Automation::Provider::IScrollItemProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(kind);
    }

    hstring LoopingSelectorItemAutomationPeer::GetNameCore()
    {
        return mux::runtime::item_text(Owner().as<Row>().Content());
    }

    Selector LoopingSelectorItemAutomationPeer::control()
    {
        for (auto current = Owner(); current; current = Node::node(current).visual_parent())
            if (auto selector = current.try_as<Selector>()) return selector;
        throw hresult_error(HRESULT(0x80040201));
    }

    int32_t LoopingSelectorItemAutomationPeer::index() { return get_self<RowImpl>(Owner().as<Row>())->index; }
    bool LoopingSelectorItemAutomationPeer::IsSelected() { return control().SelectedIndex() == index(); }
    void LoopingSelectorItemAutomationPeer::Select() { control().SelectedIndex(index()); }

    AutomationPeer::Provider LoopingSelectorItemAutomationPeer::SelectionContainer()
    {
        return ProviderFromPeer(FrameworkElementAutomationPeer::CreatePeerForElement(control()));
    }

    void LoopingSelectorItemAutomationPeer::AddToSelection()
    {
        if (!IsSelected()) throw hresult_illegal_method_call();
    }

    void LoopingSelectorItemAutomationPeer::RemoveFromSelection()
    {
        if (IsSelected()) throw hresult_illegal_method_call();
    }
}
