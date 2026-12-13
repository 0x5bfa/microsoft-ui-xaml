// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Popup/Popup.mux.h"
#include "runtime/FocusManager/FocusNavigation.h"
#include "runtime/XamlRoot/XamlRoot.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;
    using Handler = winrt::Windows::Foundation::EventHandler<Object>;
    using Node = Xaml::implementation::UIElement;
    using Root = Xaml::implementation::XamlRoot;

    void Popup::replacing(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replacing(key, old, next);
        if (&key == &ShouldConstrainToRootBoundsDescriptor && openedOnce)
            throw hresult_error(E_FAIL, L"Set ShouldConstrainToRootBounds before opening the popup.");
        if (&key == &IsOpenDescriptor && unbox_value<bool>(next))
        {
            if (disconnecting || (XamlRoot() && (!host() || host()->closing))) throw hresult_error(RO_E_CLOSED);
            if (auto target = PlacementTarget(); target && XamlRoot() && target.XamlRoot() && target.XamlRoot() != XamlRoot())
                throw hresult_invalid_argument();
        }
        if (&key == &PlacementTargetDescriptor && next)
        {
            auto target = next.as<Element>();
            if (target == element() || (XamlRoot() && target.XamlRoot() && target.XamlRoot() != XamlRoot()))
                throw hresult_invalid_argument();
        }
        if (&key == &ChildDescriptor && next)
        {
            auto child = next.as<Visual>();
            if (child.XamlRoot() && child.XamlRoot() == XamlRoot() && child == dialog.get() &&
                !node(child).association.get() && child != XamlRoot().Content()) return;
            validate_child(child);
        }
    }

    void Popup::replaced(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replaced(key, old, next);
        if (&key == &SystemBackdropDescriptor) disconnect_backdrop();
        if (&key != &IsOpenDescriptor && &key != &ChildDescriptor && &key != &PlacementTargetDescriptor) return;
        if (IsOpen() && !XamlRoot() && !association.get())
            if (auto target = PlacementTarget(); target && target.XamlRoot()) XamlRoot(target.XamlRoot());
        synchronize();
        if (&key == &IsOpenDescriptor)
            raise<Handler>(IsOpen() ? L"Microsoft.UI.Xaml.Controls.Primitives.Popup.Opened" :
                L"Microsoft.UI.Xaml.Controls.Primitives.Popup.Closed", self(), Object{ nullptr });
    }

    void Popup::prepare()
    {
        FrameworkElement::prepare();
        // IsOpen may have been set while parsing disconnected XAML.
        if (IsOpen() && !openPopup && host()) synchronize();
    }

    void Popup::changing_root(bool live)
    {
        if (!live && IsOpen())
        {
            disconnecting = true;
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ disconnecting };
            IsOpen(false);
        }
        FrameworkElement::changing_root(live);
    }

    void Popup::synchronize()
    {
        if (syncing) return;
        auto lifetime = get_strong();
        syncing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ syncing };
        for (;;)
        {
            auto root = XamlRoot();
            auto owner = host();
            auto next = IsOpen() && owner && !owner->closing ? Child() : Visual{ nullptr };
            auto child = attached.get();
            if (child && child != next)
            {
                attached = {};
                if (node(child).visual_parent() == self()) orphan(child);
                continue;
            }
            if (!next)
            {
                if (!openPopup) break;
                detach();
                continue;
            }
            if (child == next) break;
            if (!openPopup)
            {
                auto& list = get_self<Root>(root)->popups;
                std::erase_if(list, [](auto const& weak) { return !weak.get(); });
                auto popup = self().as<Primitives::Popup>();
                list.emplace_back(popup);
                openPopup = popup;
                openedOnce = true;
                previousFocus = owner->focused;
                if (auto old = previousFocus.get()) previousState = old.FocusState();
            }
            attached = next;
            animate = true;
            adopt(next);
            if (!IsOpen() || Child() != next || XamlRoot() != root) continue;
            if (IsLightDismissEnabled() && !modal())
            {
                Visuals stops;
                std::set<Visual> visited;
                tab_stops(next, nullptr, stops, visited);
                if (!stops.empty()) stops.front().Focus(Xaml::FocusState::Programmatic);
            }
            if (IsOpen() && Child() == next) announce(true);
        }
    }

    void Popup::detach()
    {
        auto popup = std::exchange(openPopup, nullptr);
        if (auto root = XamlRoot())
        {
            auto& list = get_self<Root>(root)->popups;
            std::erase_if(list, [&](auto const& weak)
            {
                auto value = weak.get();
                return !value || value == popup;
            });
        }
        layer = nullptr;
        window.reset();
        disconnect_backdrop();
        if (auto owner = host())
        {
            owner->invalidate();
            if (!owner->closing && !owner->focused.get())
                if (auto previous = previousFocus.get(); previous && previous.XamlRoot() == XamlRoot())
                    previous.Focus(previousState == Xaml::FocusState::Unfocused ? Xaml::FocusState::Programmatic : previousState);
        }
        previousFocus = {};
        announce(false);
        if (auto callback = onDismissed) callback();
    }

    void Popup::dismiss()
    {
        if (auto owner = dialog.get()) owner.Hide();
        else IsOpen(false);
    }

    using BackdropTarget = UI::Composition::ICompositionSupportsSystemBackdrop;

    void Popup::disconnect_backdrop()
    {
        auto backdrop = connectedBackdrop.get();
        connectedBackdrop = {};
        if (auto link = std::exchange(backdropLink, nullptr))
        {
            if (backdrop) backdrop.as<Media::ISystemBackdropOverrides>().OnTargetDisconnected(link.as<BackdropTarget>());
            link.Close();
        }
    }

    void Popup::place_backdrop(Container const& container, Rect bounds)
    {
        auto backdrop = SystemBackdrop();
        if (!backdrop || !container) return;
        if (!backdropLink)
        {
            connectedBackdrop = backdrop;
            backdropLink = Link::Create(container.Compositor());
            try
            {
                backdrop.as<Media::ISystemBackdropOverrides>().OnTargetConnected(backdropLink.as<BackdropTarget>(), XamlRoot());
            }
            catch (...)
            {
                disconnect_backdrop();
                throw;
            }
        }
        if (!backdropLink || connectedBackdrop.get() != backdrop) return;
        auto visual = backdropLink.PlacementVisual();
        visual.Size({ bounds.Width, bounds.Height });
        visual.Offset({ bounds.X, bounds.Y, 0 });
        container.Children().InsertAtBottom(visual);
    }
}
