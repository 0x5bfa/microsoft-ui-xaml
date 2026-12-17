// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LOOPINGSELECTORPEERS)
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
#else
#include "Automation.Peers.LoopingSelectorAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    LoopingSelectorAutomationPeer::LoopingSelectorAutomationPeer(Controls::Primitives::LoopingSelector const& value) { owner = value; }

    LoopingSelectorAutomationPeer::Type LoopingSelectorAutomationPeer::GetAutomationControlTypeCore() { return Type::List; }

    bool LoopingSelectorAutomationPeer::CanSelectMultiple() { return false; }

    bool LoopingSelectorAutomationPeer::IsSelectionRequired() { return true; }

    bool LoopingSelectorAutomationPeer::HorizontallyScrollable() { return false; }

    double LoopingSelectorAutomationPeer::HorizontalScrollPercent() { return -1; }

    double LoopingSelectorAutomationPeer::HorizontalViewSize() { return 100; }
}
#endif
