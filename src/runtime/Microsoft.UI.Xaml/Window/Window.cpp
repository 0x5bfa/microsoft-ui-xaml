// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Window/Window.mux.h"
#include "runtime/Microsoft.UI.Xaml/Application/Application.mux.h"
#include "runtime/Microsoft.UI.Xaml/WindowActivatedEventArgs/WindowActivatedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/WindowEventArgs/WindowEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/WindowSizeChangedEventArgs/WindowSizeChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/WindowVisibilityChangedEventArgs/WindowVisibilityChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"

#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Windows.UI.ViewManagement.h>

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace
    {
        using Manager = Hosting::implementation::WindowsXamlManager;
        using ApplicationView = winrt::Windows::UI::ViewManagement::ApplicationView;
        thread_local weak_ref<Xaml::Window> currentView;
        constexpr wchar_t className[] = L"WinUIDesktopWin32WindowClass";
    }

    Xaml::Window Window::Current() { return currentView.get(); }

    Window::Window()
    {
        auto& manager = Manager::current();
        queue = manager.queue;
        HMODULE module{};
        check_bool(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&procedure), &module));
        WNDCLASSEXW cls{ sizeof(cls) };
        cls.style = CS_HREDRAW | CS_VREDRAW;
        cls.lpfnWndProc = procedure;
        cls.hInstance = module;
        cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        cls.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
        cls.lpszClassName = className;
        if (!RegisterClassExW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) throw_last_error();
        handle = check_pointer(CreateWindowExW(0, className, L"WinUI Desktop", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, module, nullptr));
        try
        {
            initialize();
            auto id = UI::GetWindowIdFromWindow(handle);
            root = make_self<Root>(id);
            appWindow = NativeWindow::GetFromWindowId(id);
            chrome = make_self<WindowChrome>();
            chrome->initialize(appWindow, root->source->host);
            root->Content(chrome.as<Visual>());
            auto source = root->source;
            resize_bridge();
            source->bridge.Show();
            source->onBridgeClosed = [weak = get_weak()]
            {
                if (auto owner = weak.get()) owner->shutdown();
            };
            source->onIslandReplaced = [weak = get_weak()]
            {
                auto owner = weak.get();
                if (!owner || owner->closed || owner->closing) return;
                // The controller and its activation listener refer to the old
                // island, even though the public backdrop target is the Window.
                if (auto previous = owner->backdrop.value.get())
                {
                    auto revision = owner->backdrop.generation;
                    owner->SystemBackdrop(Media::SystemBackdrop{ nullptr });
                    if (!owner->closed && owner->backdrop.generation == revision + 1)
                        owner->SystemBackdrop(previous);
                }
            };
            takeFocus = source->TakeFocusRequested([weak = get_weak()](auto const&, auto const& args)
            {
                auto owner = weak.get();
                if (!owner || owner->closed) return;
                using Reason = Hosting::XamlSourceFocusNavigationReason;
                auto reason = args.Request().Reason();
                auto surface = owner->root->source->host;
                surface->navigate(reason == Reason::Last || reason == Reason::Left || reason == Reason::Up, true);
            });
            changed = appWindow.Changed([weak = get_weak()](auto const&, UI::Windowing::AppWindowChangedEventArgs const& args)
            {
                auto owner = weak.get();
                if (!owner || owner->closed) return;
                if (args.DidVisibilityChange() && owner->shown) owner->on_visibility(owner->Visible());
                if (args.DidPresenterChange() && !owner->closed)
                {
                    owner->apply_limits();
                    owner->apply_size();
                }
                if (!owner->closed) owner->chrome->refresh();
            });
            remember_size();
            messageTarget = std::make_unique<weak_ref<Window>>(get_weak());
            manager.windows.emplace(handle, Manager::DesktopWindow{ make_weak(get_strong().as<Xaml::Window>()) });
            SetWindowLongPtrW(handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        }
        catch (...)
        {
            release_resources();
            throw;
        }
    }

    Window::Window(Core const& window) : core(window)
    {
        if (!core) throw hresult_invalid_argument();
        auto& manager = Manager::current();
        queue = manager.queue;
        initialize();
        root = make_self<Root>();
        coreBridge = UI::Content::CoreWindowSiteBridge::Create(manager.compositor, core);
        coreBridge.Connect(root->source->island);
    }

    void Window::initialize()
    {
        stopping = queue.ShutdownStarting(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get())
            {
                owner->queueStopping = true;
                owner->shutdown();
            }
        });
    }

    void Window::attach_view()
    {
        check_open();
        if (!core || Current()) throw hresult_illegal_method_call();
        coreActivated = core.Activated(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get(); owner && !owner->closed)
            {
                auto value = make<WindowActivatedEventArgs>(WindowActivationState(args.WindowActivationState()));
                owner->activated.raise(*owner, value);
                args.Handled(value.Handled());
            }
        });
        coreResized = core.SizeChanged(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get(); owner && !owner->closed)
            {
                auto value = make<WindowSizeChangedEventArgs>(args.Size());
                owner->resized.raise(*owner, value);
                args.Handled(value.Handled());
            }
        });
        coreVisibility = core.VisibilityChanged(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get(); owner && !owner->closed)
            {
                auto value = make<WindowVisibilityChangedEventArgs>(args.Visible());
                owner->visibility.raise(*owner, value);
                args.Handled(value.Handled());
            }
        });
        coreClosed = core.Closed(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get()) args.Handled(!owner->request_close(false));
        });
        currentView = make_weak(get_strong().as<Xaml::Window>());
    }

    Window::~Window() { release_resources(); }

    void Window::check_open()
    {
        tracking.check_thread();
        if (closed) throw hresult_error(HRESULT_FROM_WIN32(ERROR_INVALID_OPERATION));
    }

    HRESULT __stdcall Window::get_WindowHandle(HWND* result) noexcept
    {
        if (!result) return E_POINTER;
        *result = handle;
        return S_OK;
    }

    Window::NativeWindow Window::AppWindow() { check_open(); return appWindow; }

    Window::Rect Window::Bounds()
    {
        check_open();
        if (core) return core.Bounds();
        if (!IsIconic(handle))
        {
            RECT r{};
            check_bool(GetClientRect(handle, &r));
            auto dpiScale = scale();
            lastBounds = { float(r.right / dpiScale), float(r.bottom / dpiScale) };
        }
        return { 0, 0, lastBounds.Width, lastBounds.Height };
    }

    bool Window::Visible()
    {
        check_open();
        return core ? core.Visible() : IsWindowVisible(handle) && !IsIconic(handle);
    }

    Window::Visual Window::Content()
    {
        check_open();
        return chrome ? chrome->Content().try_as<Visual>() : root->Content();
    }

    void Window::Content(Visual const& value)
    {
        check_open();
        if (chrome)
        {
            auto owner = chrome;
            if (owner->Content() == value) return;
            if (value) owner->validate_child(value);
            owner->Content(value);
        }
        else
        {
            auto owner = root;
            owner->Content(value);
        }
    }

    UI::Composition::Compositor Window::Compositor()
    {
        check_open();
        return root->source->host->composition.Compositor();
    }

    winrt::Windows::UI::Core::CoreDispatcher Window::Dispatcher()
    {
        tracking.check_thread();
        return core ? core.Dispatcher() : nullptr;
    }

    hstring Window::Title()
    {
        check_open();
        return core ? ApplicationView::GetForCurrentView().Title() : appWindow.Title();
    }

    void Window::Title(hstring const& value)
    {
        check_open();
        if (core) ApplicationView::GetForCurrentView().Title(value);
        else appWindow.Title(value);
    }

    bool Window::ExtendsContentIntoTitleBar()
    {
        check_open();
        return appWindow && appWindow.TitleBar().ExtendsContentIntoTitleBar();
    }

    void Window::ExtendsContentIntoTitleBar(bool value)
    {
        check_open();
        if (!appWindow) throw hresult_illegal_method_call();
        if (value == ExtendsContentIntoTitleBar()) return;
        bool preserve = explicitHeight && shown && overlapped() && !IsIconic(handle) && !IsZoomed(handle);
        auto height = Bounds().Height;
        auto owner = chrome;
        owner->extend(value);
        if (closed) return;
        chrome->refresh();
        if (closed) return;
        remember_size();
        auto before = Bounds().Height;
        apply_limits();
        if (!closed && preserve && Bounds().Height == before) Height(height);
    }

    void Window::SetTitleBar(Visual const& value)
    {
        check_open();
        if (!chrome) throw hresult_illegal_method_call();
        chrome->SetTitleBar(value);
    }

    BackdropValue Window::SystemBackdrop()
    {
        check_open();
        return { backdrop.value.get(), root->source->island };
    }

    void Window::SystemBackdrop(Media::SystemBackdrop const& value)
    {
        check_open();
        if (!closing) backdrop.set(value, get_strong().as<BackdropTarget>(), root->source->host->root);
    }

    void Window::SystemBackdrop(SystemBrush const& brush)
    {
        check_open();
        root->source->island.SystemBackdrop(brush);
    }

    void Window::Activate()
    {
        check_open();
        if (core) { core.Activate(); return; }
        if (activating) return;
        auto pin = get_strong();
        activating = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ activating };
        Manager::current().windows.at(handle).active = pin.as<Xaml::Window>();
        if (!savePlacement)
        {
            if (overlapped())
            {
                applyingPlacement = true;
                auto width = std::exchange(pendingWidth, std::nullopt);
                auto height = std::exchange(pendingHeight, std::nullopt);
                if (!restore_placement())
                {
                    if (!pendingWidth) pendingWidth = width;
                    if (!pendingHeight) pendingHeight = height;
                }
                applyingPlacement = false;
                if (closed) return;
                remember_size();
            }
            apply_size();
            if (closed) return;
        }
        ShowWindow(handle, IsIconic(handle) ? SW_RESTORE : IsZoomed(handle) ? SW_SHOWMAXIMIZED : SW_SHOW);
        if (!closed) UpdateWindow(handle);
        if (!closed) SetActiveWindow(handle);
        if (!closed) savePlacement = true;
    }

    void Window::Close()
    {
        if (closed || closing) return;
        check_open();
        if (core) core.Close();
        else request_close(false);
    }

    bool Window::request_close(bool forced)
    {
        if (closed || closing) return closed;
        auto pin = get_strong();
        closing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ closing };
        auto args = make<WindowEventArgs>();
        closedEvent.raise(*this, args);
        if (closed) return true;
        if (args.Handled() && !forced) return false;
        if (handle && !destroying)
        {
            restored = restored_size();
            if (savePlacement && overlapped()) save_placement();
        }
        try
        {
            if (auto owner = chrome) owner->disconnect();
            if (root && root->source->host)
                backdrop.set(nullptr, pin.as<BackdropTarget>(), root->source->host->root);
            closed = true;
            on_visibility(false);
        }
        catch (...)
        {
            release_resources();
            throw;
        }
        release_resources();
        return true;
    }

    void Window::shutdown() noexcept
    {
        if (closed) return;
        try { request_close(true); } catch (...) {}
        if (!closed) release_resources();
    }

    void Window::release_resources() noexcept
    {
        closed = true;
        stopping.revoke();
        coreActivated.revoke();
        coreVisibility.revoke();
        coreResized.revoke();
        coreClosed.revoke();
        activated.handlers.clear();
        resized.handlers.clear();
        visibility.handlers.clear();
        closedEvent.handlers.clear();
        if (changed && appWindow) appWindow.Changed(std::exchange(changed, {}));
        if (root)
        {
            if (takeFocus) root->source->TakeFocusRequested(std::exchange(takeFocus, {}));
            try { root->close(); } catch (...) {}
            root = nullptr;
        }
        chrome = nullptr;
        if (core)
        {
            currentView = {};
            if (coreBridge) try { coreBridge.Close(); } catch (...) {}
            coreBridge = nullptr;
            core = nullptr;
        }
        if (auto hwnd = std::exchange(handle, nullptr))
        {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            // Remove the HWND before native teardown can reenter and create a
            // replacement window. Check the list again after destruction.
            auto manager = Manager::GetForCurrentThread();
            bool registered = manager && get_self<Manager>(manager)->windows.erase(hwnd) != 0;
            if (!destroying) DestroyWindow(hwnd);
            appWindow = nullptr;
            try
            {
                if (registered && !queueStopping && get_self<Manager>(manager)->windows.empty())
                    Application::last_window_closed();
            }
            catch (...) {}
        }
    }

    void Window::on_activation(WindowActivationState state)
    {
        if (state == WindowActivationState::Deactivated)
        {
            auto focus = GetFocus();
            if (focus && IsChild(handle, focus)) lastFocus = focus;
        }
        activated.raise(*this, make<WindowActivatedEventArgs>(state));
        if (closed || state == WindowActivationState::Deactivated) return;
        if (lastFocus && IsChild(handle, lastFocus)) SetFocus(lastFocus);
        else
        {
            auto source = root->source;
            auto surface = source->host;
            if (source->attached && source->focus)
            {
                source->focus.TrySetFocus();
                if (!closed && !surface->focused.get()) surface->navigate(false, true);
            }
        }
        if (!closed && !shown)
        {
            shown = true;
            on_visibility(true);
        }
    }

    void Window::on_visibility(bool value)
    {
        if (visible == value) return;
        visible = value;
        visibility.raise(*this, make<WindowVisibilityChangedEventArgs>(value));
    }

    void Window::on_size(Size value)
    {
        if (reported == value) return;
        reported = value;
        resized.raise(*this, make<WindowSizeChangedEventArgs>(value));
    }

    void Window::resize_bridge()
    {
        if (IsIconic(handle) || !root || !root->source->bridge) return;
        RECT client{};
        check_bool(GetClientRect(handle, &client));
        root->source->bridge.MoveAndResize({ 0, 0, client.right, client.bottom });
    }

    LRESULT CALLBACK Window::procedure(HWND hwnd, UINT message, WPARAM w, LPARAM l) noexcept
    {
        auto instance = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (instance)
        {
            try
            {
                if (auto pin = instance->messageTarget->get(); pin && !pin->closed)
                    return pin->message(hwnd, message, w, l);
            }
            catch (...)
            {
                // Never unwind through User32 or turn a failed Closed callback
                // into an unconditional DefWindowProc destruction.
                if (message == WM_CLOSE) return 0;
            }
        }
        return DefWindowProcW(hwnd, message, w, l);
    }

    LRESULT Window::message(HWND hwnd, UINT message, WPARAM w, LPARAM l)
    {
        switch (message)
        {
        case WM_CLOSE:
            Close();
            return 0;
        case WM_DESTROY:
            destroying = true;
            shutdown();
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(w) == WA_INACTIVE) on_activation(WindowActivationState::Deactivated);
            else if (!HIWORD(w)) on_activation(LOWORD(w) == WA_CLICKACTIVE ?
                WindowActivationState::PointerActivated : WindowActivationState::CodeActivated);
            return 0;
        case WM_DPICHANGED:
        {
            auto r = *reinterpret_cast<RECT*>(l);
            apply_limits(All, true);
            if (!closed) SetWindowPos(hwnd, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top,
                SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER);
            if (!closed) apply_limits();
            if (!closed) chrome->refresh();
            return 0;
        }
        case WM_SIZE:
            if (w == SIZE_RESTORED && sizing) remember_size();
            resize_bridge();
            if (!closed)
            {
                auto bounds = Bounds();
                on_size({ bounds.Width, bounds.Height });
            }
            if (closed) return 0;
            if (shown) on_visibility(Visible());
            if (!closed && w == SIZE_RESTORED && !trackPending)
            {
                // Presenter changes resize the HWND before AppWindow.Changed.
                trackPending = queue.TryEnqueue([weak = get_weak()]
                {
                    if (auto owner = weak.get(); owner && !owner->closed)
                    {
                        owner->trackPending = false;
                        owner->remember_size();
                    }
                });
            }
            return 0;
        case WM_EXITSIZEMOVE:
            remember_size();
            break;
        case WM_NCRBUTTONUP:
            if (w == HTCAPTION && ExtendsContentIntoTitleBar())
            {
                auto menu = GetSystemMenu(hwnd, false);
                auto command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
                    short(LOWORD(l)), short(HIWORD(l)), 0, hwnd, nullptr);
                if (command) PostMessageW(hwnd, WM_SYSCOMMAND, command, 0);
                return 0;
            }
            break;
        }
        return DefWindowProcW(hwnd, message, w, l);
    }
}
