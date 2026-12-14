// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentDialog/ContentDialog.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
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
    ContentDialog::Peer ContentDialog::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::ContentDialogAutomationPeer>(self().as<Controls::ContentDialog>()).as<Peer>();
    }

    hstring ContentDialog::automation_name()
    {
        using Properties = Automation::AutomationProperties;
        auto name = Properties::GetName(self());
        if (!name.empty()) return name;
        auto heading = Title();
        auto value = heading ? heading : Content();
        if (auto text = value.try_as<Controls::TextBlock>()) name = text.Text();
        else if (auto control = value.try_as<Controls::ContentControl>()) name = mux::runtime::item_text(control.Content());
        else name = mux::runtime::item_text(value);
        if (heading) return name;

        // Match Popup's content fallback: one line, at most twenty words.
        bool space = true;
        uint32_t end{}, words{};
        for (uint32_t i = 0; i < name.size(); ++i)
        {
            auto ch = name[i];
            if (ch == L'\n' || ch == L'\r') return hstring(name.c_str(), i) + L"...";
            if (std::iswspace(ch))
            {
                if (!space) end = i;
                space = true;
            }
            else if (space)
            {
                if (++words > 20) return hstring(name.c_str(), end) + L"...";
                space = false;
            }
        }
        return name;
    }

    void ContentDialog::update_automation()
    {
        using Properties = Automation::AutomationProperties;
        if (auto layer = popup.get())
        {
            Properties::SetName(layer, automation_name());
            Properties::SetAutomationId(layer, Properties::GetAutomationId(self()));
            Properties::SetIsDialog(layer, true);
        }
        if (auto current = peer.get()) current.InvalidatePeer();
    }

    void ContentDialog::announce(bool opening)
    {
        using Event = Automation::Peers::AutomationEvents;
        auto id = opening ? Event::WindowOpened : Event::WindowClosed;
        if (Peer::ListenerExists(id))
            Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()).RaiseAutomationEvent(id);
    }
}
