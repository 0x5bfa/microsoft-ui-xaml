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
    using Root = Xaml::implementation::XamlRoot;

    Popup::Popup()
    {
        // An unparented popup can acquire its XamlRoot after IsOpen was set.
        // It will not be visited by the root content's measure pass.
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto popup = weak.get(); popup && popup->IsOpen()) popup->synchronize();
        });
    }

    Popup::Object Popup::initial(Property const& key)
    {
        if (&key == &ChildTransitionsDescriptor)
        {
            Media::Animation::TransitionCollection transitions;
            initialize(key, transitions);
            return transitions;
        }
        return FrameworkElement::initial(key);
    }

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
        if (&key == &ChildTransitionsDescriptor)
            if (auto child = attached.get()) child_transitions(child, true);
        if (&key == &DataContextDescriptor)
            if (auto child = Child()) node(child).context_changed();
        if (&key == &ChildDescriptor)
        {
            // A closed popup still owns its logical child. Only connect its
            // visual subtree while open, and release the association on replacement.
            if (auto child = old.try_as<Visual>(); child && child != attached.get() && node(child).visual_parent() == self())
            {
                node(child).association = {};
                node(child).context_changed();
            }
            if (auto child = next.try_as<Visual>(); child && child == Child())
            {
                node(child).association = self();
                node(child).context_changed();
            }
        }
        if (&key != &IsOpenDescriptor && &key != &ChildDescriptor && &key != &PlacementTargetDescriptor) return;
        if (IsOpen() && !XamlRoot() && !association.get())
            if (auto target = PlacementTarget(); target && target.XamlRoot()) XamlRoot(target.XamlRoot());
        synchronize();
        if (&key == &IsOpenDescriptor && IsOpen() == unbox_value<bool>(next))
            raise<Handler>(IsOpen() ? L"Microsoft.UI.Xaml.Controls.Primitives.Popup.Opened" :
                L"Microsoft.UI.Xaml.Controls.Primitives.Popup.Closed", self(), Object{ nullptr });
    }

    void Popup::prepare()
    {
        FrameworkElement::prepare();
        // IsOpen may have been set while parsing disconnected XAML.
        if (IsOpen() && !openPopup && host()) synchronize();
    }

    void Popup::child_transitions(Visual const& child, bool live)
    {
        // Feed the same transition collection used by UIElement's layout
        // animations, below the child's own style, template and local values.
        auto collection = live ? ChildTransitions() : nullptr;
        BOOL enabled = TRUE;
        if (collection) SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        if (collection && enabled)
        {
            transitionsApplied = true;
            node(child).update(TransitionsDescriptor, Source::Inherited, collection);
        }
        else if (std::exchange(transitionsApplied, false))
            node(child).update(TransitionsDescriptor, Source::Inherited, std::nullopt);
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
        std::exception_ptr failure;
        for (;;)
        {
            auto root = XamlRoot();
            auto owner = host();
            auto next = IsOpen() && owner && !owner->closing ? Child() : Visual{ nullptr };
            auto child = attached.get();
            if (child && (child != next || registeredRoot.get() != root))
            {
                attached = {};
                try { child_transitions(child, false); }
                catch (...) { failure = std::current_exception(); }
                try
                {
                    if (node(child).visual_parent() == self())
                    {
                        if (child == Child()) node(child).connect(nullptr);
                        else orphan(child);
                    }
                }
                catch (...)
                {
                    // An Unloaded handler must not strand the open reference
                    // or leave a stale popup in the root's enumeration.
                    if (child != Child() && node(child).visual_parent() == self()) node(child).association = {};
                    failure = std::current_exception();
                }
                continue;
            }
            if (!next || (openPopup && registeredRoot.get() != root))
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
                registeredRoot = root;
                openPopup = popup;
                openedOnce = true;
                if (IsLightDismissEnabled() || modal()) previousFocus = owner->focused;
                if (auto old = previousFocus.get()) previousState = old.FocusState();
            }
            attached = next;
            adopt(next);
            if (!IsOpen() || Child() != next || XamlRoot() != root) continue;
            child_transitions(next, true);
            if (!IsOpen() || Child() != next || XamlRoot() != root) continue;
            if (IsLightDismissEnabled() && !modal())
            {
                auto element = next.try_as<Element>();
                bool allowFocus = !element || element.AllowFocusOnInteraction() ||
                    element.ReadLocalValue(AllowFocusOnInteractionProperty()) == unset_value();
                Visuals stops;
                std::set<Visual> visited;
                if (allowFocus) tab_stops(next, nullptr, stops, visited);
                if (!stops.empty()) stops.front().Focus(Xaml::FocusState::Programmatic);
            }
            if (IsOpen() && Child() == next && !std::exchange(announced, true)) announce(true);
        }
        if (failure) std::rethrow_exception(failure);
    }

    void Popup::detach()
    {
        auto popup = std::exchange(openPopup, nullptr);
        if (auto root = registeredRoot.get())
        {
            auto& list = get_self<Root>(root)->popups;
            std::erase_if(list, [&](auto const& weak)
            {
                auto value = weak.get();
                return !value || value == popup;
            });
        }
        registeredRoot = {};
        layer = nullptr;
        window.reset();
        std::exception_ptr failure;
        auto attempt = [&](auto action)
        {
            try { action(); }
            catch (...) { if (!failure) failure = std::current_exception(); }
        };
        attempt([&] { disconnect_backdrop(); });
        attempt([&]
        {
            if (auto owner = host())
            {
                owner->invalidate();
                if (!owner->closing && !owner->focused.get())
                    if (auto previous = previousFocus.get(); previous && previous.XamlRoot() == XamlRoot())
                        previous.Focus(previousState == Xaml::FocusState::Unfocused ? Xaml::FocusState::Programmatic : previousState);
            }
        });
        previousFocus = {};
        if (std::exchange(announced, false)) attempt([&] { announce(false); });
        if (auto callback = onDismissed) attempt(callback);
        if (failure) std::rethrow_exception(failure);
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
