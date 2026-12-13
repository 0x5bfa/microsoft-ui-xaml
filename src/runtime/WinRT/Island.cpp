// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Application/Application.mux.h"
#include "runtime/ConnectedAnimationService/ConnectedAnimationService.mux.h"
#include "runtime/DesktopWindowXamlSource/DesktopWindowXamlSource.mux.h"
#include "runtime/DesktopWindowXamlSourceGotFocusEventArgs/DesktopWindowXamlSourceGotFocusEventArgs.mux.h"
#include "runtime/DesktopWindowXamlSourceTakeFocusRequestedEventArgs/DesktopWindowXamlSourceTakeFocusRequestedEventArgs.mux.h"
#include "runtime/UIElement/UIElement.mux.h"
#include "runtime/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/WinRT/Host.h"
#include "runtime/XamlIsland/BackdropTarget.h"
#include "runtime/XamlOptionalChanges/XamlOptionalChanges.mux.h"
#include "runtime/XamlRoot/XamlRoot.mux.h"
#include "runtime/XamlRootChangedEventArgs/XamlRootChangedEventArgs.mux.h"
#include "runtime/XamlShutdownCompletedOnThreadEventArgs/XamlShutdownCompletedOnThreadEventArgs.mux.h"
#include "runtime/XamlSourceFocusNavigationRequest/XamlSourceFocusNavigationRequest.mux.h"
#include "runtime/XamlSourceFocusNavigationResult/XamlSourceFocusNavigationResult.mux.h"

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
            if (state->sourceBackdrop == next || !state->island) return;
            Xaml::implementation::replace_backdrop(state->sourceBackdrop, next,
                state->island.as<Xaml::implementation::BackdropTarget>(), root, state->backdropGeneration,
                [state](Xaml::Media::SystemBackdrop const& update) { state->sourceBackdrop = update; });
        }

        LRESULT CALLBACK input(HWND window, UINT message, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data)
        {
            if (message == WM_NCDESTROY) RemoveWindowSubclass(window, input, id);
            auto source = reinterpret_cast<DesktopWindowXamlSource*>(data);
            auto host = source->host;
            if (host && !source->closed)
            {
                try
                {
                    if (message == WM_SIZE) source->synchronize();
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
        check_open();
        if (bridge) throw hresult_illegal_method_call();
        auto& owner = WindowsXamlManager::current();
        auto visual = owner.compositor.CreateContainerVisual();
        bridge = Bridge::Create(owner.compositor, parent);
        island = Island::Create(visual);
        bridge.Connect(island);
        auto window = UI::GetWindowFromWindowId(bridge.WindowId());
        host = std::make_shared<mux::runtime::Host>(mux::runtime::Size{}, window);
        host->composition = visual;
        host->listen(host, island);
        // The bridge HWND and the island's input site are distinct windows.
        // Moving focus to the input site must not clear logical XAML focus.
        focus = UI::Input::InputFocusController::GetForIsland(island);
        keyboard = UI::Input::InputKeyboardSource::GetForIsland(island);
        gained = focus.GotFocus([weak = get_weak()](auto const&, auto const& args)
        {
            auto source = weak.get();
            if (!source || source->closed) return;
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
        auto dispatch = [weak = std::weak_ptr(host)](bool down)
        {
            return [weak, down](auto const&, UI::Input::KeyEventArgs const& args)
            {
                auto surface = weak.lock();
                if (!surface || surface->closing || args.Handled()) return;
                auto status = args.KeyStatus();
                if (surface->key(args.VirtualKey(), down, { status.RepeatCount, status.ScanCode, status.IsExtendedKey,
                    status.IsMenuKeyDown, status.WasKeyDown, status.IsKeyReleased })) args.Handled(true);
            };
        };
        down = keyboard.KeyDown(dispatch(true));
        up = keyboard.KeyUp(dispatch(false));
        systemDown = keyboard.SystemKeyDown(dispatch(true));
        systemUp = keyboard.SystemKeyUp(dispatch(false));
        character = keyboard.CharacterReceived([weak = std::weak_ptr(host)](auto const&, UI::Input::CharacterReceivedEventArgs const& args)
        {
            auto surface = weak.lock();
            if (!surface || surface->closing || args.Handled()) return;
            auto status = args.KeyStatus();
            if (surface->character(char16_t(args.KeyCode()), { status.RepeatCount, status.ScanCode, status.IsExtendedKey,
                status.IsMenuKeyDown, status.WasKeyDown, status.IsKeyReleased })) args.Handled(true);
        });
        get_self<Xaml::implementation::XamlRoot>(host->root)->island = island;
        get_self<Xaml::implementation::XamlRoot>(host->root)->source = get_strong().as<Source>();
        host->requestFrame = [weak = get_weak()] { if (auto source = weak.get()) source->schedule(); };
        changed = island.StateChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto source = weak.get()) source->synchronize();
        });
        check_bool(SetWindowSubclass(window, input, 1, reinterpret_cast<DWORD_PTR>(this)));
        owner.roots.emplace_back(get_strong().as<Source>());
        synchronize();
        if (!closed && content) Content(content);
    }

    void DesktopWindowXamlSource::synchronize()
    {
        if (closed || !island || !host || !host->root) return;
        auto surface = host;
        auto root = surface->root;
        source_backdrop(root, backdrop);
        if (closed || !surface->root) return;
        auto state = get_self<Xaml::implementation::XamlRoot>(root);
        bool visible = state->IsHostVisible();
        bool visibilityChanged = std::exchange(state->siteVisible, visible) != visible;
        if (island.IsConnected())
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
        if (visibilityChanged) state->changed(root, make<Xaml::implementation::XamlRootChangedEventArgs>());
    }

    void DesktopWindowXamlSource::Content(Visual const& value)
    {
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
        if (pending || closed) return;
        pending = WindowsXamlManager::current().queue.TryEnqueue([weak = get_weak()]
        {
            if (auto source = weak.get()) source->present();
        });
    }

    void DesktopWindowXamlSource::present()
    {
        pending = false;
        if (closed) return;
        auto surface = host;
        source_backdrop(surface->root, backdrop);
        if (!closed) surface->render();
    }

    bool DesktopWindowXamlSource::HasFocus()
    {
        check_open();
        return focus && focus.HasFocus();
    }

    Hosting::XamlSourceFocusNavigationResult DesktopWindowXamlSource::NavigateFocus(Request const& request)
    {
        check_open();
        if (!request || !host) throw hresult_invalid_argument();
        auto reason = request.Reason();
        auto surface = host;
        bool reverse = reason == Direction::Last || reason == Direction::Left || reason == Direction::Up;
        bool moved = surface->navigate(reverse, true);
        if (!moved && !closed) takeFocus(get_strong().as<Source>(), make<DesktopWindowXamlSourceTakeFocusRequestedEventArgs>(request));
        return make<XamlSourceFocusNavigationResult>(moved);
    }

    void DesktopWindowXamlSource::Close()
    {
        if (closed) return;
        check_open();
        closed = true;
        if (island && changed) island.StateChanged(changed);
        if (gained) focus.GotFocus(gained);
        if (lost) focus.LostFocus(lost);
        if (down) keyboard.KeyDown(down);
        if (up) keyboard.KeyUp(up);
        if (systemDown) keyboard.SystemKeyDown(systemDown);
        if (systemUp) keyboard.SystemKeyUp(systemUp);
        if (character) keyboard.CharacterReceived(character);
        keyboard = nullptr;
        focus = nullptr;
        if (host)
        {
            if (host->root)
            {
                // A callback failure cannot leave the bridge connected.
                try { source_backdrop(host->root, nullptr); } catch (hresult_error const&) {}
            }
            if (host->window) RemoveWindowSubclass(host->window, input, 1);
            host->close();
            host.reset();
        }
        content = nullptr;
        backdrop = nullptr;
        if (island) island.Close();
        island = nullptr;
        if (bridge) bridge.Close();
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
    }
}
