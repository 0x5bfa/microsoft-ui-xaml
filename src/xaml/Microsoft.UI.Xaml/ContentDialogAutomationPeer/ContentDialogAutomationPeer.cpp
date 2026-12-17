// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialog.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include <cwctype>

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using DialogImpl = Controls::implementation::ContentDialog;

    // For popup placement the Window pattern is on the containing popup.
    // In-place dialogs have no such ancestor and provide it themselves.
    struct ContentDialogAutomationPeer : implements<ContentDialogAutomationPeer, Automation::Provider::IWindowProvider,
        FrameworkElementAutomationPeer, no_module_lock>
    {
        explicit ContentDialogAutomationPeer(Controls::ContentDialog const& value) { owner = value; }
        Controls::ContentDialog dialog()
        {
            auto value = Owner().try_as<Controls::ContentDialog>();
            if (!value) throw hresult_error(HRESULT(0x80040201));
            return value;
        }

        hstring GetClassNameCore() override { return L"ContentDialog"; }
        hstring GetNameCore() override { return get_self<DialogImpl>(dialog())->automation_name(); }
        bool IsDialogCore() override { return get_self<DialogImpl>(dialog())->is_in_place(); }
        bool IsControlElementCore() override { return get_self<DialogImpl>(dialog())->showing(); }
        Type GetAutomationControlTypeCore() override { return IsDialogCore() ? Type::Window : Type::Pane; }
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::Window && IsDialogCore()) return get_strong().as<Automation::Provider::IWindowProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
        bool IsModal() { return get_self<DialogImpl>(dialog())->showing(); }
        bool IsTopmost() { return IsModal(); }
        bool Maximizable() { return false; }
        bool Minimizable() { return false; }
        Automation::WindowVisualState VisualState() { return Automation::WindowVisualState::Normal; }
        Automation::WindowInteractionState InteractionState()
        {
            auto value = dialog();
            auto impl = get_self<DialogImpl>(value);
            return impl->is_closing() || !impl->showing() ? Automation::WindowInteractionState::Closing :
                Automation::WindowInteractionState::ReadyForUserInteraction;
        }
        void Close()
        {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            dialog().Hide();
        }
        void SetVisualState(Automation::WindowVisualState const& state)
        {
            if (state != Automation::WindowVisualState::Normal) throw hresult_illegal_method_call();
        }
        bool WaitForInputIdle(int32_t)
        {
            return InteractionState() == Automation::WindowInteractionState::ReadyForUserInteraction;
        }
    };
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_CONTENTDIALOGAUTOMATIONPEER
#include "xaml/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialog.cpp"
#undef WINUI_XAML_FROM_CONTENTDIALOGAUTOMATIONPEER
}
