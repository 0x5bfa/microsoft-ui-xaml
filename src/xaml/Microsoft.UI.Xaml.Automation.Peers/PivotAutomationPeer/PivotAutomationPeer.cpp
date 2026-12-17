// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PIVOTPEERS)
    AutomationPeer::Object PivotAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
        if (kind == Pattern::Scroll) return get_strong().as<Automation::Provider::IScrollProvider>();
        return ItemsControlAutomationPeer::GetPatternCore(kind);
    }

    com_array<AutomationPeer::Provider> PivotAutomationPeer::GetSelection()
    {
        auto index = Owner().as<Controls::Pivot>().SelectedIndex();
        auto children = GetChildrenCore();
        if (index < 0 || uint32_t(index) >= children.Size()) return {};
        return { ProviderFromPeer(children.GetAt(index)) };
    }

    bool PivotAutomationPeer::HorizontallyScrollable()
    {
        auto control = Owner().as<Controls::Pivot>();
        return !control.IsLocked() && control.Items() && control.Items().Size() > 1;
    }

    double PivotAutomationPeer::HorizontalViewSize()
    {
        return HorizontallyScrollable() ? 100.0 / Owner().as<Controls::Pivot>().Items().Size() : 100.0;
    }

    double PivotAutomationPeer::HorizontalScrollPercent()
    {
        auto control = Owner().as<Controls::Pivot>();
        return HorizontallyScrollable() ? control.SelectedIndex() * 100.0 / (control.Items().Size() - 1) : -1;
    }

    void PivotAutomationPeer::Scroll(Automation::ScrollAmount horizontal, Automation::ScrollAmount vertical)
    {
        using Amount = Automation::ScrollAmount;
        if (vertical != Amount::NoAmount) throw hresult_invalid_argument();
        if (horizontal == Amount::NoAmount) return;
        if (!HorizontallyScrollable()) throw hresult_illegal_method_call();
        auto control = Owner().as<Controls::Pivot>();
        auto index = control.SelectedIndex();
        auto count = int32_t(control.Items().Size());
        switch (horizontal)
        {
        case Amount::SmallIncrement: case Amount::LargeIncrement: ++index; break;
        case Amount::SmallDecrement: case Amount::LargeDecrement: --index; break;
        default: throw hresult_invalid_argument();
        }
        if (control.IsHeaderItemsCarouselEnabled()) index = (index + count) % count;
        control.SelectedIndex(std::clamp(index, 0, count - 1));
    }

    void PivotAutomationPeer::SetScrollPercent(double horizontal, double vertical)
    {
        if (vertical != -1) throw hresult_invalid_argument();
        if (horizontal == -1) return;
        if (!std::isfinite(horizontal) || horizontal < 0 || horizontal > 100) throw hresult_invalid_argument();
        if (!HorizontallyScrollable()) throw hresult_illegal_method_call();
        auto control = Owner().as<Controls::Pivot>();
        control.SelectedIndex(int32_t(std::round((control.Items().Size() - 1) * horizontal / 100.0)));
    }

    Peers::ItemAutomationPeer PivotAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
        return Peers::PivotItemDataAutomationPeer(item, get_strong().as<Peers::PivotAutomationPeer>());
    }
#else
#include "Automation.Peers.PivotAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    PivotAutomationPeer::PivotAutomationPeer(Controls::Pivot const& value) { owner = value; }

    PivotAutomationPeer::Type PivotAutomationPeer::GetAutomationControlTypeCore() { return Type::Tab; }

    bool PivotAutomationPeer::CanSelectMultiple() { return false; }

    bool PivotAutomationPeer::IsSelectionRequired() { return true; }

    bool PivotAutomationPeer::VerticallyScrollable() { return false; }

    double PivotAutomationPeer::VerticalScrollPercent() { return -1; }

    double PivotAutomationPeer::VerticalViewSize() { return 100; }
}
#endif
