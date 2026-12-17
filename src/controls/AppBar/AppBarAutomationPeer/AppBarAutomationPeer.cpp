// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_APPBAR)
    AutomationPeer::Object AppBarAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Toggle || pattern == Pattern::ExpandCollapse ||
            (pattern == Pattern::Window && Owner() && Owner().as<Controls::AppBar>().IsOpen()))
            return get_strong().as<Object>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    Automation::ExpandCollapseState AppBarAutomationPeer::ExpandCollapseState()
    {
        return Owner().as<Controls::AppBar>().IsOpen() ? Automation::ExpandCollapseState::Expanded :
            Automation::ExpandCollapseState::Collapsed;
    }

    Automation::ToggleState AppBarAutomationPeer::ToggleState()
    {
        return Owner().as<Controls::AppBar>().IsOpen() ? Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    void AppBarAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        auto bar = Owner().as<Controls::AppBar>();
        bar.IsOpen(!bar.IsOpen());
    }

    void AppBarAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::AppBar>().IsOpen(true);
    }

    void AppBarAutomationPeer::Collapse()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::AppBar>().IsOpen(false);
    }
#else
#include "Automation.Peers.AppBarAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AppBarAutomationPeer::AppBarAutomationPeer(Controls::AppBar const& value) { owner = value; }

    hstring AppBarAutomationPeer::GetClassNameCore() { return L"ApplicationBar"; }

    AppBarAutomationPeer::Type AppBarAutomationPeer::GetAutomationControlTypeCore()
    {
            auto type = FrameworkElementAutomationPeer::GetAutomationControlTypeCore();
            return type == Type::Custom ? Type::AppBar : type;
        }

    bool AppBarAutomationPeer::IsModal() { return true; }

    bool AppBarAutomationPeer::IsTopmost() { return true; }

    bool AppBarAutomationPeer::Maximizable() { return false; }

    bool AppBarAutomationPeer::Minimizable() { return false; }

    Automation::WindowInteractionState AppBarAutomationPeer::InteractionState() { return Automation::WindowInteractionState::Running; }

    Automation::WindowVisualState AppBarAutomationPeer::VisualState() { return Automation::WindowVisualState::Normal; }

    void AppBarAutomationPeer::Close() { tracking.check_thread(); }

    void AppBarAutomationPeer::SetVisualState(Automation::WindowVisualState const&) { tracking.check_thread(); }

    bool AppBarAutomationPeer::WaitForInputIdle(int32_t) { tracking.check_thread(); return false; }
}
#endif
