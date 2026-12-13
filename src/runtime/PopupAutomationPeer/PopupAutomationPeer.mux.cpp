// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Popup/Popup.mux.h"
#include "controls/InfoBar/BarResources.h"
#include "runtime/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using PopupControl = Controls::Primitives::Popup;
    using PopupImpl = Controls::Primitives::implementation::Popup;
    using Node = Xaml::implementation::UIElement;

    // This peer is internal. The public IDL exposes it through AutomationPeer
    // and IWindowProvider only.
    struct PopupAutomationPeer : implements<PopupAutomationPeer, Automation::Provider::IWindowProvider,
        FrameworkElementAutomationPeer, no_module_lock>
    {
        explicit PopupAutomationPeer(PopupControl const& value) { owner = value; }

        PopupControl popup()
        {
            auto value = Owner().try_as<PopupControl>();
            if (!value) throw hresult_error(HRESULT(0x80040201));
            return value;
        }

        Type GetAutomationControlTypeCore() override { return Type::Window; }
        hstring GetClassNameCore() override { return L"Popup"; }
        hstring GetNameCore() override
        {
            auto name = FrameworkElementAutomationPeer::GetNameCore();
            if (name.empty()) name = Controls::implementation::bar_resource(L"UIA_POPUP_NAME", L"Popup");
            return name;
        }
        bool IsDialogCore() override
        {
            return get_self<PopupImpl>(popup())->modal() || FrameworkElementAutomationPeer::IsDialogCore();
        }
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::Window && (popup().IsLightDismissEnabled() || IsDialogCore()))
                return get_strong().as<Automation::Provider::IWindowProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
        Rect GetBoundingRectangleCore() override
        {
            auto value = popup();
            auto child = value.Child();
            return value.IsOpen() && child ? Node::node(child).absolute() : Rect{};
        }
        collections::IVector<Peer> GetChildrenCore() override
        {
            auto peers = single_threaded_vector<Peer>();
            auto append = [&](auto&& visit, Xaml::UIElement const& child) -> void
            {
                if (auto peer = CreatePeerForElement(child)) peers.Append(peer);
                else for (auto const& nested : Node::node(child).children()) visit(visit, nested);
            };
            auto value = popup();
            if (auto child = value.Child(); child && value.IsOpen()) append(append, child);
            return peers;
        }
        Peer GetPeerFromPointCore(Point const& point) override
        {
            auto value = popup();
            if (auto child = value.Child(); child && value.IsOpen())
                for (auto item = Node::node(child).hit(point.X, point.Y); item; item = Node::node(item).visual_parent())
                    if (auto peer = CreatePeerForElement(item)) return peer;
            return nullptr;
        }
        bool Maximizable() { return false; }
        bool Minimizable() { return false; }
        bool IsModal() { return popup().IsOpen(); }
        bool IsTopmost() { return popup().IsOpen(); }
        Automation::WindowInteractionState InteractionState()
        {
            return popup().IsOpen() ? Automation::WindowInteractionState::Running : Automation::WindowInteractionState::Closing;
        }
        Automation::WindowVisualState VisualState() { return Automation::WindowVisualState::Normal; }
        void Close()
        {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            get_self<PopupImpl>(popup())->dismiss();
        }
        void SetVisualState(Automation::WindowVisualState const& state)
        {
            if (state != Automation::WindowVisualState::Normal) throw hresult_illegal_method_call();
        }
        bool WaitForInputIdle(int32_t) { return popup().IsOpen() && !Node::node(popup()).arranging; }
    };
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    Popup::Peer Popup::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::PopupAutomationPeer>(self().as<Primitives::Popup>()).as<Peer>();
    }

    void Popup::announce(bool opened)
    {
        using Event = Automation::Peers::AutomationEvents;
        if (!modal() && !IsLightDismissEnabled()) return;
        auto event = opened ? Event::WindowOpened : Event::WindowClosed;
        if (Peer::ListenerExists(event))
            Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()).RaiseAutomationEvent(event);
    }
}
