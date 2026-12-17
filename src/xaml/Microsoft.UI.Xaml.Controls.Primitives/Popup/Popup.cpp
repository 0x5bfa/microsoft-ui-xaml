// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_POPUPLAYOUT)
    Popup::Rect Popup::place(Size available, Size extent)
    {
        auto mode = DesiredPlacement();
        auto target = PlacementTarget();
        auto matrix = world_transform();
        auto origin = matrix.TransformPoint({ 0, 0 });
        auto area = placement_area(*this, available);
        float x = origin.x, y = origin.y;
        bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        if (rtl) x -= extent.Width;
        if (target && target.XamlRoot() == XamlRoot() && mode != Mode::Auto)
        {
            auto anchor = node(target).absolute();
            // Work in coordinates relative to the selected monitor's available
            // area. Its origin can lie outside the window on either axis.
            anchor.X -= area.X;
            anchor.Y -= area.Y;
            auto entry = std::find_if(std::begin(placements), std::end(placements),
                [mode](auto const& item) { return item.mode == mode; });
            if (entry == std::end(placements)) throw hresult_invalid_argument();
            bool vertical = entry->vertical;
            bool after = entry->after != (rtl && !vertical);
            int align = rtl && vertical ? -entry->align : entry->align;
            float start = vertical ? anchor.Y : anchor.X;
            float end = start + (vertical ? anchor.Height : anchor.Width);
            float length = vertical ? extent.Height : extent.Width;
            float limit = vertical ? area.Height : area.Width;
            float cross = vertical ? anchor.X : anchor.Y;
            float span = vertical ? anchor.Width : anchor.Height;
            float width = vertical ? extent.Width : extent.Height;
            float bound = vertical ? area.Width : area.Height;
            if (overflow(after ? start - length : end, length, limit) <
                overflow(after ? end : start - length, length, limit)) after = !after;
            if (overflow(aligned(cross, span, width, -align), width, bound) <
                overflow(aligned(cross, span, width, align), width, bound)) align = -align;
            (vertical ? y : x) = after ? end : start - length;
            (vertical ? x : y) = aligned(cross, span, width, align);
            x += area.X;
            y += area.Y;
            for (auto const& option : placements)
                if (option.vertical == vertical && option.after == (after != (rtl && !vertical)) &&
                    option.align == (rtl && vertical ? -align : align)) mode = option.mode;
        }
        x += float(HorizontalOffset()) * (rtl ? -1.f : 1.f);
        y += float(VerticalOffset());
        if ((target && mode != Mode::Auto) || (!IsConstrainedToRootBounds() && !modal()))
        {
            x = std::clamp(x, area.X, area.X + std::max(0.f, area.Width - extent.Width));
            y = std::clamp(y, area.Y, area.Y + std::max(0.f, area.Height - extent.Height));
        }
        if (actual != mode)
        {
            actual = mode;
            raise<winrt::Windows::Foundation::EventHandler<Object>>(
                L"Microsoft.UI.Xaml.Controls.Primitives.Popup.ActualPlacementChanged", self(), Object{ nullptr });
        }
        if (matrix.Invert())
        {
            auto local = matrix.TransformPoint({ x, y });
            x = local.x;
            y = local.y;
        }
        return { x, y, extent.Width, extent.Height };
    }

    void Popup::present(Surface& frame, Size size)
    {
        auto child = attached.get();
        auto root = XamlRoot();
        if (!child || !root || Visibility() != Xaml::Visibility::Visible) return;
        auto current = [&] { return IsOpen() && XamlRoot() == root && attached.get() == child; };
        auto area = placement_area(*this, size);
        child.Measure({ area.Width, area.Height });
        if (!current()) return;
        auto slot = place(size, modal() ? size : child.DesiredSize());
        if (!current()) return;
        child.Arrange(slot);
        if (!current()) return;
        if (drawSmoke || (IsLightDismissEnabled() && LightDismissOverlayMode() == Controls::LightDismissOverlayMode::On))
        {
            Media::Brush brush{ nullptr };
            if (auto value = resource(modal() ? L"ContentDialogSmokeFill" : L"PopupLightDismissOverlayBackground"))
                brush = value->try_as<Media::Brush>();
            if (!brush) brush = Media::SolidColorBrush(winrt::Windows::UI::Color{ 82, 0, 0, 0 });
            frame.fill({ 0, 0, size.Width, size.Height }, brush, 1);
        }
        auto original = frame.container;
        auto parent = original;
        if (parent && !IsConstrainedToRootBounds())
        {
            parent = window_parent(node(child).absolute());
            if (!parent || !current()) return;
        }
        if (parent)
        {
            if (!layer) layer = parent.Compositor().CreateContainerVisual();
            if (auto old = layer.Parent()) old.Children().Remove(layer);
            layer.Children().RemoveAll();
            layer.Size({ size.Width, size.Height });
            auto matrix = world_transform();
            layer.TransformMatrix({ matrix._11, matrix._12, 0, 0, matrix._21, matrix._22, 0, 0,
                0, 0, 1, 0, matrix._31, matrix._32, 0, 1 });
            layer.Opacity(float(Opacity()));
            place_backdrop(layer, node(child).bounds);
            if (!current()) return;
            parent.Children().InsertAtTop(layer);
            frame.container = layer;
        }
        struct Restore { Surface& frame; Container parent; ~Restore() { frame.container = parent; } } restore{ frame, original };
        node(child).draw(frame, Opacity());
    }
#elif defined(WINUI_XAML_FROM_POPUPWINDOW)
    bool Popup::IsConstrainedToRootBounds()
    {
        return ShouldConstrainToRootBounds() || !host() || !host()->composition || !XamlRoot().ContentIsland();
    }

    Container Popup::window_parent(Rect bounds)
    {
        auto root = XamlRoot();
        auto site = window;
        if (!site)
        {
            site = std::make_shared<PopupWindow>();
            site->connect(root, host()->composition.Compositor());
            if (!openPopup || XamlRoot() != root) return nullptr;
            window = site;
        }
        if (bounds.Width <= 0 || bounds.Height <= 0)
        {
            site->bridge.Hide();
            return nullptr;
        }
        auto converter = root.CoordinateConverter();
        auto screen = converter.ConvertLocalToScreen(bounds);
        screen.Width = std::max(1, screen.Width);
        screen.Height = std::max(1, screen.Height);
        auto position = converter.ConvertScreenToLocal(winrt::Windows::Graphics::PointInt32{ screen.X, screen.Y });
        *site->offset = position;
        site->content.Offset({ -position.X, -position.Y, 0 });
        site->content.Size({ bounds.Width, bounds.Height });
        site->bridge.MoveAndResize(screen);
        if (window == site && !site->bridge.IsVisible()) site->bridge.Show();
        return site->content;
    }
#elif defined(WINUI_XAML_FROM_POPUPAUTOMATIONPEER)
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
#else
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Popup/Popup.h"
#include "xaml/Microsoft.UI.Xaml.Input/FocusManager/FocusNavigation.h"
#include "xaml/Microsoft.UI.Xaml/XamlRoot/XamlRoot.h"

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
                bool allowFocus = !element || element.AllowFocusOnInteraction();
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

    bool Popup::DefaultShouldConstrainToRootBounds() { return true; }

    Popup::Mode Popup::ActualPlacement() { tracking.check_thread(); return actual; }

    Popup::Size Popup::ArrangeOverride(Size const&) { return {}; }

    bool Popup::modal() const { return !!dialog.get(); }
}
#endif
