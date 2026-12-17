// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TEACHINGTIP)
    Automation::WindowInteractionState TeachingTipAutomationPeer::InteractionState()
    {
        using State = Automation::WindowInteractionState;
        auto tip = Tip();
        if (!tip) return State::BlockedByModalWindow;
        if (get_self<Controls::implementation::TeachingTip>(tip)->IsIdle())
            return tip.IsOpen() ? State::ReadyForUserInteraction : State::BlockedByModalWindow;
        return tip.IsOpen() ? State::Running : State::Closing;
    }
#else
#include "Automation.Peers.TeachingTipAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    TeachingTipAutomationPeer::TeachingTipAutomationPeer(Controls::TeachingTip const& value) { owner = value; }

    TeachingTipAutomationPeer::Type TeachingTipAutomationPeer::GetAutomationControlTypeCore() { return IsModal() ? Type::Window : Type::Pane; }

    hstring TeachingTipAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::TeachingTip>()); }

    TeachingTipAutomationPeer::Object TeachingTipAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            if (pattern == Pattern::Window && IsModal()) return get_strong().as<Object>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

    bool TeachingTipAutomationPeer::IsModal() { auto tip = Tip(); return tip && tip.IsLightDismissEnabled(); }

    bool TeachingTipAutomationPeer::IsTopmost() { auto tip = Tip(); return tip && tip.IsOpen(); }

    bool TeachingTipAutomationPeer::Maximizable() { return false; }

    bool TeachingTipAutomationPeer::Minimizable() { return false; }

    Automation::WindowVisualState TeachingTipAutomationPeer::VisualState() { return Automation::WindowVisualState::Normal; }

    void TeachingTipAutomationPeer::Close() { if (auto tip = Tip()) tip.IsOpen(false); }

    void TeachingTipAutomationPeer::SetVisualState(Automation::WindowVisualState const& value)
    {
            if (value != Automation::WindowVisualState::Normal) throw hresult_illegal_method_call();
        }

    bool TeachingTipAutomationPeer::WaitForInputIdle(int32_t)
    {
            auto state = InteractionState();
            return state == Automation::WindowInteractionState::ReadyForUserInteraction ||
                state == Automation::WindowInteractionState::BlockedByModalWindow;
        }

    Controls::TeachingTip TeachingTipAutomationPeer::Tip() { return Owner().try_as<Controls::TeachingTip>(); }
}
#endif
