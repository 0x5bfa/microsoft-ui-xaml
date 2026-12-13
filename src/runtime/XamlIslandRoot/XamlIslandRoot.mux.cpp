// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include <winrt/Microsoft.UI.Xaml.Documents.h>
#include "runtime/XamlIslandRoot/XamlIslandRoot.mux.h"
#include "runtime/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/XamlRoot/XamlRoot.mux.h"
#include "runtime/XamlRootChangedEventArgs/XamlRootChangedEventArgs.mux.h"
#include "runtime/XamlSourceFocusNavigationRequest/XamlSourceFocusNavigationRequest.mux.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    namespace
    {
        using Host = mux::runtime::Host;
        using Node = Xaml::implementation::UIElement;
        using Reason = Hosting::XamlSourceFocusNavigationReason;
        thread_local std::map<Host*, weak_ref<Controls::Panel>> islands;

        Reason translate(UI::Input::FocusNavigationReason reason)
        {
            using InputReason = UI::Input::FocusNavigationReason;
            switch (reason)
            {
            case InputReason::First: return Reason::First;
            case InputReason::Last: return Reason::Last;
            case InputReason::Left: return Reason::Left;
            case InputReason::Right: return Reason::Right;
            case InputReason::Up: return Reason::Up;
            case InputReason::Down: return Reason::Down;
            case InputReason::Restore: return Reason::Restore;
            default: return Reason::Programmatic;
            }
        }
    }

    XamlIslandRoot::XamlIslandRoot() : source(make_self<DesktopWindowXamlSource>()) {}

    XamlIslandRoot::~XamlIslandRoot()
    {
        try { close(); } catch (...) {}
    }

    void XamlIslandRoot::initialize(UI::WindowId parent)
    {
        source->check_open();
        if (source->host) throw hresult_illegal_method_call();
        auto& manager = WindowsXamlManager::current();
        if (parent.Value)
        {
            source->Initialize(parent);
        }
        else
        {
            // A host-provided bridge will connect this island later. Share the
            // desktop source's content, scheduling and shutdown paths without
            // creating a second bridge or a hidden HWND.
            auto visual = manager.compositor.CreateContainerVisual();
            auto island = UI::Content::ContentIsland::Create(visual);
            source->island = island;
            auto surface = std::make_shared<Host>(mux::runtime::Size{});
            source->host = surface;
            surface->composition = visual;
            get_self<Xaml::implementation::XamlRoot>(surface->root)->island = island;
            get_self<Xaml::implementation::XamlRoot>(surface->root)->source = source.as<Hosting::DesktopWindowXamlSource>();
            surface->requestFrame = [weak = source->get_weak()]
            {
                if (auto current = weak.get()) current->schedule();
            };
            source->changed = island.StateChanged([weak = source->get_weak()](auto const&, auto const&)
            {
                if (auto current = weak.get()) current->synchronize();
            });
            connected = island.Connected([weak = source->get_weak()](auto const&, auto const&)
            {
                if (auto current = weak.get(); current && !current->closed)
                {
                    auto host = current->host;
                    host->listen(host, current->island);
                    current->synchronize();
                }
            });
            disconnected = island.Disconnected([weak = source->get_weak()](auto const&, auto const&)
            {
                if (auto current = weak.get(); current && !current->closed)
                {
                    auto host = current->host;
                    host->connection.reset();
                    host->pointers.clear();
                    current->synchronize();
                }
            });
            connect_input();
            manager.roots.emplace_back(source.as<Hosting::DesktopWindowXamlSource>());
        }
        islands[source->host.get()] = make_weak(get_strong().as<Controls::Panel>());
    }

    void XamlIslandRoot::connect_input()
    {
        auto const& island = source->island;
        auto& focus = source->focus;
        focus = UI::Input::InputFocusController::GetForIsland(island);
        navigation = focus.NavigateFocusRequested([weak = source->get_weak()](auto const&, UI::Input::FocusNavigationRequestEventArgs const& args)
        {
            auto current = weak.get();
            if (!current || current->closed) return;
            auto request = args.Request();
            auto hint = request.HintRect();
            auto reason = translate(request.Reason());
            bool moved{};
            if (reason == Reason::Restore && current->host->focused.get())
                moved = current->focus.TrySetFocus();
            else
                moved = current->NavigateFocus(make<XamlSourceFocusNavigationRequest>(reason,
                    hint ? hint.Value() : mux::runtime::Rect{}, request.CorrelationId())).WasFocusMoved();
            using Result = UI::Input::FocusNavigationResult;
            args.Result(moved ? Result::Moved : Result::NotMoved);
        });

        auto weak = std::weak_ptr(source->host);
        source->gained = focus.GotFocus([weak](auto const&, auto const& args)
        {
            if (auto host = weak.lock(); host && !host->closing)
            {
                args.Handled(true);
                if (auto target = host->focused.get()) Node::node(target).notify_focus(true);
            }
        });
        source->lost = focus.LostFocus([weak](auto const&, auto const&)
        {
            if (auto host = weak.lock(); host && !host->closing)
                if (auto target = host->focused.get()) Node::node(target).notify_focus(false);
        });
        auto dispatch = [weak](bool down)
        {
            return [weak, down](auto const&, UI::Input::KeyEventArgs const& args)
            {
                auto host = weak.lock();
                if (!host || host->closing || args.Handled()) return;
                auto status = args.KeyStatus();
                if (host->key(args.VirtualKey(), down, { status.RepeatCount, status.ScanCode, status.IsExtendedKey,
                    status.IsMenuKeyDown, status.WasKeyDown, status.IsKeyReleased })) args.Handled(true);
            };
        };
        auto& keyboard = source->keyboard;
        keyboard = UI::Input::InputKeyboardSource::GetForIsland(island);
        source->down = keyboard.KeyDown(dispatch(true));
        source->up = keyboard.KeyUp(dispatch(false));
        source->systemDown = keyboard.SystemKeyDown(dispatch(true));
        source->systemUp = keyboard.SystemKeyUp(dispatch(false));
        source->character = keyboard.CharacterReceived([weak](auto const&, UI::Input::CharacterReceivedEventArgs const& args)
        {
            auto host = weak.lock();
            if (!host || host->closing || args.Handled()) return;
            auto status = args.KeyStatus();
            if (host->character(char16_t(args.KeyCode()), { status.RepeatCount, status.ScanCode, status.IsExtendedKey,
                status.IsMenuKeyDown, status.WasKeyDown, status.IsKeyReleased })) args.Handled(true);
        });
    }

    void XamlIslandRoot::content(Xaml::UIElement const& value)
    {
        source->check_open();
        if (value && !source->bridge && source->island.LayoutDirection() == UI::Content::ContentLayoutDirection::RightToLeft)
            throw hresult_error(HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED), L"Use XAML FlowDirection for RTL content.");
        source->Content(value);
    }

    void XamlIslandRoot::close()
    {
        if (source->closed) return;
        source->check_open();
        islands.erase(source->host.get());
        if (navigation) source->focus.NavigateFocusRequested(navigation);
        if (connected) source->island.Connected(connected);
        if (disconnected) source->island.Disconnected(disconnected);
        source->Close();
    }

    com_ptr<IXamlIslandRoot> XamlIslandRoot::GetIslandFromElement(Xaml::DependencyObject const& element)
    {
        Xaml::XamlRoot root{ nullptr };
        if (auto visual = element.try_as<Xaml::UIElement>()) root = visual.XamlRoot();
        else if (auto text = element.try_as<Documents::TextElement>()) root = text.XamlRoot();
        if (root)
        {
            auto pos = islands.find(get_self<Xaml::implementation::XamlRoot>(root)->host);
            if (pos != islands.end())
                if (auto panel = pos->second.get()) return panel.as<IXamlIslandRoot>();
        }
        return {};
    }

    HRESULT __stdcall XamlIslandRoot::get_Content(void** result) noexcept try
    {
        if (!result) return E_POINTER;
        *result = nullptr;
        *result = detach_abi(source->Content());
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    HRESULT __stdcall XamlIslandRoot::put_Content(void* value) noexcept try
    {
        Xaml::UIElement element{ nullptr };
        copy_from_abi(element, value);
        content(element);
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    HRESULT __stdcall XamlIslandRoot::get_FocusController(void** result) noexcept try
    {
        if (!result) return E_POINTER;
        *result = nullptr;
        source->check_open();
        *result = detach_abi(source->focus.as<mux::runtime::Object>());
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    HRESULT __stdcall XamlIslandRoot::SetScreenOffsetOverride(Point value) noexcept try
    {
        source->check_open();
        if (!std::isfinite(value.X) || !std::isfinite(value.Y) ||
            value.X < double(INT_MIN) || value.X > double(INT_MAX) ||
            value.Y < double(INT_MIN) || value.Y > double(INT_MAX)) return E_INVALIDARG;
        auto root = source->host->root;
        auto state = get_self<Xaml::implementation::XamlRoot>(root);
        winrt::Windows::Graphics::PointInt32 origin{ int32_t(std::round(value.X)), int32_t(std::round(value.Y)) };
        if (state->screenOrigin == origin) return S_OK;
        state->screenOrigin = origin;
        source->host->invalidate();
        state->changed(root, make<Xaml::implementation::XamlRootChangedEventArgs>());
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    XamlIslandRoot::Point XamlIslandRoot::screen_offset()
    {
        source->check_open();
        auto state = get_self<Xaml::implementation::XamlRoot>(source->host->root);
        auto origin = state->screenOrigin ? *state->screenOrigin : source->island.CoordinateConverter().ConvertLocalToScreen(Point{});
        return { float(origin.X), float(origin.Y) };
    }

    HRESULT __stdcall XamlIslandRoot::TrySetFocus(boolean* result) noexcept try
    {
        if (!result) return E_POINTER;
        *result = false;
        source->check_open();
        *result = source->focus.HasFocus() || source->focus.TrySetFocus();
        return S_OK;
    }
    catch (...) { return to_hresult(); }
}
