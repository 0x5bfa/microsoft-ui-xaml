// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LOOPINGSELECTORPEERS)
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
#else
#include "Automation.Peers.LoopingSelectorItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    LoopingSelectorItemAutomationPeer::LoopingSelectorItemAutomationPeer(Controls::Primitives::LoopingSelectorItem const& value) { owner = value; }

    LoopingSelectorItemAutomationPeer::Type LoopingSelectorItemAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }

    void LoopingSelectorItemAutomationPeer::ScrollIntoView() { Select(); }
}
#endif
