// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Application/Application.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/ConnectedAnimationService/ConnectedAnimationService.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSource/DesktopWindowXamlSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSourceGotFocusEventArgs/DesktopWindowXamlSourceGotFocusEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSourceTakeFocusRequestedEventArgs/DesktopWindowXamlSourceTakeFocusRequestedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml/XamlIsland/BackdropTarget.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/XamlIslandRoot/XamlIslandRoot.mux.h"
#include "runtime/Microsoft.UI.Xaml.Settings/XamlOptionalChanges/XamlOptionalChanges.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRootChangedEventArgs/XamlRootChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/XamlShutdownCompletedOnThreadEventArgs/XamlShutdownCompletedOnThreadEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/XamlSourceFocusNavigationRequest/XamlSourceFocusNavigationRequest.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/XamlSourceFocusNavigationResult/XamlSourceFocusNavigationResult.mux.h"

#include <winrt/Microsoft.UI.Interop.h>
#include <commctrl.h>

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    namespace
    {
        // The shutdown handler holds the strong reference until this queue is drained.
        thread_local weak_ref<Hosting::WindowsXamlManager> manager;
        std::mutex managerMutex;
        size_t activeManagers{};
        void release_manager()
        {
            std::scoped_lock lock(managerMutex);
            if (--activeManagers == 0) mux::runtime::release_identifiers();
        }

        using Node = Xaml::implementation::UIElement;
        using Direction = Hosting::XamlSourceFocusNavigationReason;

        // DesktopWindowXamlSource may receive a backdrop before the bridge
        // exists. Its ContentIsland is the composition target for that source.
        void source_backdrop(Xaml::XamlRoot root, Xaml::Media::SystemBackdrop next)
        {
            auto state = get_self<Xaml::implementation::XamlRoot>(root);
            if ((next && state->sourceBackdrop == next) || !state->island) return;
            Xaml::implementation::replace_backdrop(state->sourceBackdrop, next,
                state->island.as<Xaml::implementation::BackdropTarget>(), root, state->backdropGeneration,
                [state](Xaml::Media::SystemBackdrop const& update) { state->sourceBackdrop = update; });
        }

        LRESULT CALLBACK input(HWND window, UINT message, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data)
        {
            if (message == WM_NCDESTROY) RemoveWindowSubclass(window, input, id);
            auto source = reinterpret_cast<DesktopWindowXamlSource*>(data)->get_strong();
            if (!source->closed && source->host && source->host->window == window)
            {
                try
                {
                    if (message == WM_NCDESTROY) source->host->window = nullptr;
                    else if (message == WM_SIZE) source->synchronize();
                }
                catch (...) { return DefSubclassProc(window, message, w, l); }
            }
            return DefSubclassProc(window, message, w, l);
        }
    }

    WindowsXamlManager::Manager WindowsXamlManager::GetForCurrentThread()
    {
        // No live manager is observable from a shutdown completion callback.
        auto value = manager.get();
        if (value && get_self<WindowsXamlManager>(value)->shuttingDown) return nullptr;
        return value;
    }

    WindowsXamlManager::Manager WindowsXamlManager::InitializeForCurrentThread()
    {
        if (auto current = manager.get())
        {
            get_self<WindowsXamlManager>(current)->verify();
            return current;
        }
        auto queue = Queue::GetForCurrentThread();
        if (!queue) throw hresult_wrong_thread();
        Settings::implementation::XamlOptionalChanges::Lock();
        mux::runtime::attach_dispatcher(queue);
        // Count initialization as well as live queues. The previous UI thread
        // can shut down while this thread is activating XAML types.
        {
            std::scoped_lock lock(managerMutex);
            ++activeManagers;
        }
        try
        {
            auto value = make_self<WindowsXamlManager>();
            value->queue = queue;
            value->compositor = UI::Composition::Compositor();
            auto result = value.as<Manager>();
            manager = result;
            value->subscription = queue.FrameworkShutdownStarting([value](auto const&, Shutdown const& args)
            {
                value->shutdown(args);
            });
            try { Xaml::implementation::Application::initialize_island(); }
            catch (...)
            {
                queue.FrameworkShutdownStarting(value->subscription);
                throw;
            }
            return result;
        }
        catch (...)
        {
            manager = {};
            release_manager();
            throw;
        }
    }

    WindowsXamlManager& WindowsXamlManager::current()
    {
        return *get_self<WindowsXamlManager>(InitializeForCurrentThread());
    }

    void WindowsXamlManager::verify()
    {
        if (shuttingDown) throw hresult_error(RO_E_CLOSED);
        if (!queue.HasThreadAccess()) throw hresult_wrong_thread();
    }

    void WindowsXamlManager::shutdown(Shutdown const& args)
    {
        if (shuttingDown) return;
        auto pin = get_strong().as<Manager>();
        shuttingDown = true;
        queue.FrameworkShutdownStarting(subscription);
        frames.reset();
        std::exception_ptr failure;
        auto finish = [&failure](auto action)
        {
            try { action(); }
            catch (...) { if (!failure) failure = std::current_exception(); }
        };
        auto sources = std::move(roots);
        for (auto& weak : sources)
            if (auto source = weak.get()) finish([&] { source.Close(); });
        if (animations)
        {
            finish([&] { get_self<Xaml::Media::Animation::implementation::ConnectedAnimationService>(animations)->close(); });
            animations = nullptr;
        }
        focusEvents.reset();
        keyTips.reset();
        testHooks = nullptr;
        Xaml::implementation::Application::shutdown();
        compositor = nullptr;
        release_manager();
        finish([] { mux::runtime::shutdown_thread(); });
        finish([&] { completed(pin, make<XamlShutdownCompletedOnThreadEventArgs>(args)); });
        completed.clear();
        manager = {};
        queue = nullptr;
        if (failure) std::rethrow_exception(failure);
    }

    DesktopWindowXamlSource::~DesktopWindowXamlSource()
    {
        try { Close(); } catch (...) {}
    }

    void DesktopWindowXamlSource::check_open()
    {
        if (thread != GetCurrentThreadId()) throw hresult_wrong_thread();
        if (closed) throw hresult_error(RO_E_CLOSED);
    }

    void DesktopWindowXamlSource::Initialize(UI::WindowId const& parent)
    {
        if (closed) throw hresult_error(E_UNEXPECTED);
        check_open();
        if (initializing) throw hresult_illegal_method_call();
        auto parentWindow = UI::GetWindowFromWindowId(parent);
        if (!parentWindow || GetWindowThreadProcessId(parentWindow, nullptr) != thread)
            throw hresult_error(E_UNEXPECTED);
        initializing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ initializing };
        auto& owner = WindowsXamlManager::current();
        auto visual = owner.compositor.CreateContainerVisual();
        auto next = Bridge::Create(owner.compositor, parent);
        Island target{ nullptr };
        try
        {
            // Prepare the replacement before disturbing a live site. In
            // particular a bad parent must not orphan the original tree.
            target = Island::Create(visual);
            next.Connect(target);
            auto window = UI::GetWindowFromWindowId(next.WindowId());
            RECT bounds{};
            check_bool(GetClientRect(parentWindow, &bounds));
            check_bool(SetWindowPos(window, nullptr, 0, 0, bounds.right, bounds.bottom,
                SWP_NOACTIVATE | SWP_NOCOPYBITS | SWP_NOZORDER | SWP_SHOWWINDOW));
            bind_bridge(next, target, visual, window);
        }
        catch (...)
        {
            if (bridge != next)
            {
                try { if (target && !target.IsClosed()) target.Close(); } catch (...) {}
                try { if (!next.IsClosed()) next.Close(); } catch (...) {}
            }
            throw;
        }
    }

    void DesktopWindowXamlSource::bind_bridge(Bridge const& next, Island const& target,
        mux::runtime::Container const& visual, HWND window)
    {
        check_open();
        if (!host)
        {
            host = std::make_shared<mux::runtime::Host>(mux::runtime::Size{});
            WindowsXamlManager::current().roots.emplace_back(get_strong().as<Source>());
        }
        auto surface = host;
        auto automation = surface->window == window ? std::move(surface->automation) :
            mux::runtime::attach_automation(window, surface->root);
        detach_bridge();
        if (closed)
        {
            mux::runtime::detach_automation(automation);
            throw hresult_error(RO_E_CLOSED);
        }
        // Old site notifications are revoked. Keep both objects alive until
        // the new site is published, including across callbacks and failures.
        struct PreviousSite
        {
            Bridge bridge;
            Island island;
            ~PreviousSite()
            {
                try { if (island && !island.IsClosed()) island.Close(); } catch (...) {}
                try { if (bridge && !bridge.IsClosed()) bridge.Close(); } catch (...) {}
            }
        } previous{ bridge != next ? bridge : nullptr, island };
        bridge = next;
        island = target;
        surface->window = window;
        surface->automation = std::move(automation);
        surface->frame = {};
        host->composition = visual;
        check_bool(SetWindowSubclass(window, input, 1, reinterpret_cast<DWORD_PTR>(this)));
        bridgeClosed = bridge.FrameworkClosed([weak = get_weak(), identity = winrt::get_abi(bridge)]
        {
            if (auto source = weak.get(); source && winrt::get_abi(source->bridge) == identity)
            {
                source->bridgeClosed = {};
                source->bridge = nullptr;
                if (auto notify = source->onBridgeClosed) notify();
                source->Close();
            }
        });
        attach_island();
        if (!closed && previous.island)
        {
            if (auto notify = onIslandReplaced) notify();
        }
        if (!closed && content) Content(content);
    }

    void DesktopWindowXamlSource::reconnect()
    {
        // Composition teardown can dispose the island while leaving the
        // DesktopChildSiteBridge, HWND and XAML element tree alive.
        if (closed || initializing || !bridge || bridge.IsClosed() || !host || !host->window) return;
        initializing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ initializing };
        auto site = bridge;
        auto visual = WindowsXamlManager::current().compositor.CreateContainerVisual();
        auto target = Island::Create(visual);
        try
        {
            site.Connect(target);
            check_open();
            bind_bridge(site, target, visual, UI::GetWindowFromWindowId(site.WindowId()));
        }
        catch (...)
        {
            try { if (island != target && !target.IsClosed()) target.Close(); } catch (...) {}
            throw;
        }
    }

    void DesktopWindowXamlSource::attach_island()
    {
        auto state = get_self<Xaml::implementation::XamlRoot>(host->root);
        state->island = island;
        state->source = get_strong().as<Source>();
        host->requestFrame = [weak = get_weak()] { if (auto source = weak.get()) source->schedule(); };
        // The bridge HWND and the island's input site are distinct windows.
        // Moving focus to the input site must not clear logical XAML focus.
        focus = UI::Input::InputFocusController::GetForIsland(island);
        connect_navigation();
        keyboard = UI::Input::InputKeyboardSource::GetForIsland(island);
        gained = focus.GotFocus([weak = get_weak()](auto const&, auto const& args)
        {
            auto source = weak.get();
            if (!source || source->closed || !source->attached) return;
            args.Handled(true);
            if (auto target = source->host->focused.get())
            {
                // Activating the island and moving focus within it each raise a routed event.
                Node::node(target).notify_focus(true);
            }
            else
            {
                auto request = make<XamlSourceFocusNavigationRequest>(Direction::Restore);
                source->gotFocus(source.as<Source>(), make<DesktopWindowXamlSourceGotFocusEventArgs>(request));
            }
        });
        lost = focus.LostFocus([weak = std::weak_ptr(host)](auto const&, auto const&)
        {
            if (auto surface = weak.lock(); surface && !surface->closing)
                if (auto target = surface->focused.get()) Node::node(target).notify_focus(false);
        });
        auto dispatch = [weak = get_weak()](bool down)
        {
            return [weak, down](auto const&, UI::Input::KeyEventArgs const& args)
            {
                auto source = weak.get();
                if (!source || !source->attached || source->closed || args.Handled()) return;
                auto surface = source->host;
                auto status = args.KeyStatus();
                if (surface->key(args.VirtualKey(), down, { status.RepeatCount, status.ScanCode, status.IsExtendedKey,
                    status.IsMenuKeyDown, status.WasKeyDown, status.IsKeyReleased })) args.Handled(true);
            };
        };
        down = keyboard.KeyDown(dispatch(true));
        up = keyboard.KeyUp(dispatch(false));
        systemDown = keyboard.SystemKeyDown(dispatch(true));
        systemUp = keyboard.SystemKeyUp(dispatch(false));
        character = keyboard.CharacterReceived([weak = get_weak()](auto const&, UI::Input::CharacterReceivedEventArgs const& args)
        {
            auto source = weak.get();
            if (!source || !source->attached || source->closed || args.Handled()) return;
            auto surface = source->host;
            auto status = args.KeyStatus();
            if (surface->character(char16_t(args.KeyCode()), { status.RepeatCount, status.ScanCode, status.IsExtendedKey,
                status.IsMenuKeyDown, status.WasKeyDown, status.IsKeyReleased })) args.Handled(true);
        });
        auto sync = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto source = weak.get()) source->synchronize();
        };
        changed = island.StateChanged(sync);
        if (auto events = island.try_as<UI::Content::IContentIslandExperimental>())
        {
            connected = events.Connected(sync);
            disconnected = events.Disconnected(sync);
        }
        if (bridge)
        {
            islandClosed = island.FrameworkClosed([weak = get_weak(), identity = winrt::get_abi(island)]
            {
                auto source = weak.get();
                if (!source || source->closed || winrt::get_abi(source->island) != identity) return;
                auto previous = source->island;
                source->disconnect_site();
                if (source->closed || source->island != previous) return;
                source->disconnect_input();
                auto owner = WindowsXamlManager::GetForCurrentThread();
                if (!owner || source->closed) return;
                // Wait for the old island to finish disconnecting. Closing
                // the bridge or explicitly reattaching cancels this work.
                get_self<WindowsXamlManager>(owner)->queue.TryEnqueue([weak, revision = source->generation]
                {
                    if (auto current = weak.get(); current && current->generation == revision) current->reconnect();
                });
            });
        }
        synchronize();
    }

    void DesktopWindowXamlSource::synchronize()
    {
        if (closed || detaching || !island || !host || !host->root) return;
        auto surface = host;
        auto root = surface->root;
        bool live = !island.IsClosed() && island.IsConnected();
        bool transition = live != attached;
        if (transition && live)
        {
            surface->listen(surface, island);
            attached = true;
            surface->invalidate();
        }
        else if (transition)
        {
            disconnect_site();
            if (closed || attached) return;
        }
        auto revision = generation;
        if (attached) source_backdrop(root, backdrop);
        if (closed || !surface->root || revision != generation) return;
        auto state = get_self<Xaml::implementation::XamlRoot>(root);
        bool visible = state->IsHostVisible();
        bool visibilityChanged = std::exchange(state->siteVisible, visible) != visible;
        if (attached)
        {
            auto size = island.ActualSize();
            auto scale = island.RasterizationScale();
            mux::runtime::Size next{ size.x, size.y };
            if (root.Size() != next || root.RasterizationScale() != scale)
            {
                surface->resize(next, scale);
                return; // resize already notified observers, including a simultaneous visibility change.
            }
        }
        if (visibilityChanged || transition) state->changed(root, make<Xaml::implementation::XamlRootChangedEventArgs>());
    }

    void DesktopWindowXamlSource::Content(Visual const& value)
    {
        if (closed)
        {
            if (!value) return;
            throw hresult_error(E_UNEXPECTED);
        }
        check_open();
        auto surface = host;
        // Publish the proposed value before Loaded and XamlRoot.Changed.
        // An event handler may close this source or install different content.
        auto next = value;
        content = next;
        if (surface)
        {
            try { surface->content(next); }
            catch (...)
            {
                if (!closed && surface->root) content = get_self<Xaml::implementation::XamlRoot>(surface->root)->content;
                throw;
            }
            if (!closed && surface->root) content = get_self<Xaml::implementation::XamlRoot>(surface->root)->content;
        }
    }

    void DesktopWindowXamlSource::schedule()
    {
        if (pending || closed || !attached) return;
        auto owner = WindowsXamlManager::GetForCurrentThread();
        if (!owner) return;
        pending = get_self<WindowsXamlManager>(owner)->queue.TryEnqueue([weak = get_weak(), revision = generation]
        {
            if (auto source = weak.get(); source && revision == source->generation) source->present();
        });
    }

    void DesktopWindowXamlSource::present()
    {
        pending = false;
        if (closed || !attached || !host || !host->root) return;
        auto surface = host;
        auto revision = generation;
        source_backdrop(surface->root, backdrop);
        if (!closed && revision == generation && attached) surface->render();
    }

    bool DesktopWindowXamlSource::HasFocus()
    {
        if (thread != GetCurrentThreadId()) throw hresult_wrong_thread();
        return !closed && attached && focus && focus.HasFocus();
    }

    Hosting::XamlSourceFocusNavigationResult DesktopWindowXamlSource::NavigateFocus(Request const& request)
    {
        if (thread != GetCurrentThreadId()) throw hresult_wrong_thread();
        if (!request) throw hresult_invalid_argument();
        if (closed || !attached || !host) return make<XamlSourceFocusNavigationResult>(false);
        auto reason = request.Reason();
        auto surface = host;
        bool reverse = reason == Direction::Last || reason == Direction::Left || reason == Direction::Up;
        bool moved = surface->navigate(reverse, true);
        if (!moved && !closed) takeFocus(get_strong().as<Source>(), make<DesktopWindowXamlSourceTakeFocusRequestedEventArgs>(request));
        return make<XamlSourceFocusNavigationResult>(moved);
    }

    void DesktopWindowXamlSource::disconnect_site() noexcept
    {
        ++generation;
        pending = attached = false;
        auto surface = host;
        if (!surface) return;
        surface->connection.reset();
        auto revision = generation;
        // CaptureLost can synchronously close the host or reattach the source.
        while (!surface->pointers.empty())
        {
            auto [id, pointer] = *surface->pointers.begin();
            try
            {
                if (pointer->holdTimer) pointer->holdTimer.Stop();
                if (auto target = pointer->captured.get()) surface->release_capture(target, pointer->pointer);
            }
            catch (...) {}
            if (generation != revision || attached) return;
            surface->pointers.erase(id);
        }
        surface->lastTap = {};
        surface->lastTapTime = 0;
        if (surface->root)
        {
            try { source_backdrop(surface->root, nullptr); } catch (...) {}
        }
    }

    void DesktopWindowXamlSource::disconnect_input() noexcept
    {
        if (navigation) focus.NavigateFocusRequested(std::exchange(navigation, {}));
        if (gained) focus.GotFocus(std::exchange(gained, {}));
        if (lost) focus.LostFocus(std::exchange(lost, {}));
        if (down) keyboard.KeyDown(std::exchange(down, {}));
        if (up) keyboard.KeyUp(std::exchange(up, {}));
        if (systemDown) keyboard.SystemKeyDown(std::exchange(systemDown, {}));
        if (systemUp) keyboard.SystemKeyUp(std::exchange(systemUp, {}));
        if (character) keyboard.CharacterReceived(std::exchange(character, {}));
        keyboard = nullptr;
        focus = nullptr;
    }

    void DesktopWindowXamlSource::detach_bridge() noexcept
    {
        if (std::exchange(detaching, true)) return;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ detaching };
        if (bridgeClosed) bridge.FrameworkClosed(std::exchange(bridgeClosed, {}));
        if (islandClosed) island.FrameworkClosed(std::exchange(islandClosed, {}));
        if (changed) island.StateChanged(std::exchange(changed, {}));
        if (connected) island.Connected(std::exchange(connected, {}));
        if (disconnected) island.Disconnected(std::exchange(disconnected, {}));
        disconnect_input();
        auto surface = host;
        if (!surface) return;
        if (surface->window) RemoveWindowSubclass(surface->window, input, 1);
        disconnect_site();
        if (!surface->root) return;
        mux::runtime::detach_automation(surface->automation);
        surface->window = nullptr;
    }

    void DesktopWindowXamlSource::Close()
    {
        if (closed) return;
        check_open();
        closed = true;
        std::exception_ptr failure;
        auto finish = [&failure](auto action)
        {
            try { action(); }
            catch (...) { if (!failure) failure = std::current_exception(); }
        };
        detach_bridge();
        if (auto surface = std::move(host))
        {
            XamlIslandRoot::forget(surface.get());
            auto root = surface->root;
            finish([&] { surface->close(); });
            // Even if an Unloaded handler failed, a retained XamlRoot must
            // never expose the old HWND or a dangling Host pointer.
            if (root)
            {
                auto state = get_self<Xaml::implementation::XamlRoot>(root);
                state->host = nullptr;
                state->island = nullptr;
                state->source = {};
                state->content = nullptr;
                state->sourceBackdrop = nullptr;
                state->siteVisible = false;
                state->changed.clear();
            }
        }
        content = nullptr;
        backdrop = nullptr;
        gotFocus.clear();
        takeFocus.clear();
        onIslandReplaced = onBridgeClosed = {};
        if (island) finish([&] { if (!island.IsClosed()) island.Close(); });
        island = nullptr;
        if (bridge) finish([&] { if (!bridge.IsClosed()) bridge.Close(); });
        bridge = nullptr;
        if (auto owner = manager.get())
        {
            auto& roots = get_self<WindowsXamlManager>(owner)->roots;
            std::erase_if(roots, [this](auto& weak)
            {
                auto source = weak.get();
                return !source || get_self<DesktopWindowXamlSource>(source) == this;
            });
        }
        if (failure) std::rethrow_exception(failure);
    }
}
