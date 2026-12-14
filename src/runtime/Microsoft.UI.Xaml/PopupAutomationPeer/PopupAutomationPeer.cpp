// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/Popup/Popup.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"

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
        bool IsOffscreenCore() override
        {
            auto value = popup();
            if (!value.IsOpen() || !value.Child()) return true;
            if (value.IsConstrainedToRootBounds()) return FrameworkElementAutomationPeer::IsOffscreenCore();
            // A windowed popup may be completely outside the parent island.
            auto root = value.XamlRoot();
            auto bounds = GetBoundingRectangleCore();
            return !root || !root.IsHostVisible() || value.Visibility() != Xaml::Visibility::Visible ||
                value.Child().Visibility() != Xaml::Visibility::Visible || bounds.Width <= 0 || bounds.Height <= 0;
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
    using FactoryPeer = Automation::Peers::FrameworkElementAutomationPeer;

    static Automation::Peers::AutomationPeer root_peer(Popup& popup)
    {
        auto root = popup.XamlRoot();
        auto content = root ? root.Content() : nullptr;
        if (!content || content == popup.self() || popup.visual_parent()) return nullptr;
        if (auto peer = FactoryPeer::CreatePeerForElement(content)) return peer;
        // Match the HWND fragment root used by AutomationConnection when
        // root content is a layout-only panel without a control peer.
        auto element = content.try_as<Xaml::FrameworkElement>();
        if (!element) return nullptr;
        FactoryPeer peer(element);
        Popup::node(content).peer.set(peer);
        return peer;
    }

    Popup::Peer Popup::OnCreateAutomationPeer()
    {
        auto result = make_self<Automation::Peers::implementation::PopupAutomationPeer>(self().as<Primitives::Popup>()).as<Peer>();
        if (IsOpen()) result.SetParent(root_peer(*this));
        return result;
    }

    void Popup::announce(bool opened)
    {
        using Event = Automation::Peers::AutomationEvents;
        using Change = Automation::Peers::AutomationStructureChangeType;
        auto event = opened ? Event::WindowOpened : Event::WindowClosed;
        bool notify = (modal() || IsLightDismissEnabled()) && Peer::ListenerExists(event);
        bool structure = Peer::ListenerExists(Event::StructureChanged);
        auto current = peer.get();
        if (!current && !notify && !structure) return;
        if (!current) current = FactoryPeer::CreatePeerForElement(self());
        auto parent = root_peer(*this);
        if (opened && parent) current.SetParent(parent);
        if (notify) current.RaiseAutomationEvent(event);
        if (structure && parent) parent.RaiseStructureChangedEvent(opened ? Change::ChildAdded : Change::ChildRemoved, current);
        if (!opened && !visual_parent()) current.SetParent(nullptr);
    }
}
