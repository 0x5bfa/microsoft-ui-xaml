// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/PopupHost/PopupHost.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/Popup/Popup.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"

namespace mux::runtime::popups
{
    using Popup = xaml::Controls::Primitives::Popup;
    using Implementation = xaml::Controls::Primitives::implementation::Popup;
    using Node = xaml::implementation::UIElement;

    // Layout, focus events and light dismiss may mutate the stack.
    static std::vector<Popup> snapshot(Host& host)
    {
        std::vector<Popup> result;
        if (auto root = host.root)
        {
            auto& list = winrt::get_self<xaml::implementation::XamlRoot>(root)->popups;
            for (auto const& weak : list)
                if (auto popup = weak.get(); popup && popup.IsOpen()) result.push_back(popup);
        }
        return result;
    }

    void draw(Host& host, Size size)
    {
        for (auto const& popup : snapshot(host))
        {
            if (host.closing || !host.root) return;
            if (popup.IsOpen() && popup.XamlRoot() == host.root)
                winrt::get_self<Implementation>(popup)->present(host.frame, size);
        }
    }

    void close(Host& host)
    {
        auto stack = snapshot(host);
        for (auto it = stack.rbegin(); it != stack.rend(); ++it)
        {
            if (!it->IsOpen()) continue;
            // A failed app callback during shutdown cannot block the rest of
            // the stack or the host's subsequent disconnection of root content.
            try { it->IsOpen(false); }
            catch (winrt::hresult_error const&) {}
            try
            {
                if (!Node::node(*it).association.get() && it->XamlRoot() == host.root) it->XamlRoot(nullptr);
            }
            catch (winrt::hresult_error const&) {}
        }
    }

    bool pointer(Host& host, PointerAction action, Point position, Visual& target)
    {
        if (action == PointerAction::Exit || action == PointerAction::Lost || action == PointerAction::Cancel)
            return false;
        auto stack = snapshot(host);
        for (auto it = stack.rbegin(); it != stack.rend(); ++it)
        {
            auto child = it->Child();
            if (!child || it->Visibility() != xaml::Visibility::Visible || !it->IsHitTestVisible()) continue;
            if (auto hit = Node::node(child).hit(position.X, position.Y))
            {
                target = hit;
                return false;
            }
            if (!it->IsLightDismissEnabled() && !winrt::get_self<Implementation>(*it)->modal()) continue;
            target = nullptr;
            if (action != PointerAction::Down) return false;
            if (it->IsLightDismissEnabled()) winrt::get_self<Implementation>(*it)->dismiss();
            return true;
        }
        return false;
    }

    static bool contains(Visual const& parent, Visual child)
    {
        for (; child; child = Node::node(child).visual_parent())
            if (child == parent) return true;
        return false;
    }

    Visual scope(Host& host)
    {
        auto stack = snapshot(host);
        auto current = host.focused.get();
        for (auto it = stack.rbegin(); it != stack.rend(); ++it)
        {
            auto child = it->Child();
            if (child && (winrt::get_self<Implementation>(*it)->modal() || contains(child, current))) return child;
        }
        return nullptr;
    }

    bool allows_focus(Host& host, Visual const& value)
    {
        if (!value || host.closing) return true;
        for (auto const& layer : host.overlays)
            if (contains(layer.presenter, value)) return true;
        auto stack = snapshot(host);
        for (auto it = stack.rbegin(); it != stack.rend(); ++it)
        {
            if (contains(it->Child(), value)) return true;
            if (winrt::get_self<Implementation>(*it)->modal()) return false;
        }
        return true;
    }

    bool key(Host& host, Key value, Modifiers modifiers)
    {
        auto stack = snapshot(host);
        for (auto it = stack.rbegin(); it != stack.rend(); ++it)
        {
            auto implementation = winrt::get_self<Implementation>(*it);
            if (auto handler = implementation->dialogKey) return handler(value, modifiers);
            if (it->IsLightDismissEnabled() && (value == Key::Escape || value == Key::GamepadB))
            {
                implementation->dismiss();
                return true;
            }
        }
        return false;
    }
}
