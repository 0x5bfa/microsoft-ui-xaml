// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LOOPINGSELECTORPEERS)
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
#else
#include "Automation.Peers.LoopingSelectorItemDataAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    LoopingSelectorItemDataAutomationPeer::Type LoopingSelectorItemDataAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }

    int32_t LoopingSelectorItemDataAutomationPeer::GetPositionInSetCore() { return position + 1; }
}
#endif
