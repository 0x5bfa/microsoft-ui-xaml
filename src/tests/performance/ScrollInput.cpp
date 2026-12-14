// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "ScrollInput.h"
#include <winrt/Windows.System.h>
#include <winrt/Microsoft.UI.Input.h>
#include <winrt/Microsoft.UI.Xaml.Input.h>
#include <cmath>
#include <memory>

using namespace winrt;
namespace xaml = Microsoft::UI::Xaml;

namespace
{
    // Keep the Island dispatcher running during the pauses in Scenarios.cs.
    void pump(DWORD milliseconds)
    {
        auto end = GetTickCount64() + milliseconds;
        for (;;)
        {
            MSG msg{};
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                if (msg.message == WM_QUIT) throw hresult_canceled();
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            auto now = GetTickCount64();
            if (now >= end) return;
            if (MsgWaitForMultipleObjectsEx(0, nullptr, DWORD(end - now), QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_FAILED)
                throw_last_error();
        }
    }

    void foreground(HWND window)
    {
        if (GetForegroundWindow() != window || GetAncestor(GetFocus(), GA_ROOT) != window)
            throw hresult_error(E_ABORT, L"The performance Island lost input focus.");
    }

    void check_target(HWND window, POINT point)
    {
        foreground(window);
        if (GetAncestor(WindowFromPoint(point), GA_ROOT) != window)
            throw hresult_error(E_ABORT, L"Keep the performance window visible during input measurement.");
    }

    void press(HWND window, WORD key)
    {
        foreground(window);
        INPUT events[2]{};
        events[0].type = events[1].type = INPUT_KEYBOARD;
        events[0].ki.wVk = events[1].ki.wVk = key;
        events[1].ki.dwFlags = KEYEVENTF_KEYUP;
        check_bool(SendInput(2, events, sizeof(INPUT)) == 2);
    }

    struct MousePosition
    {
        POINT original{}, target{};
        bool moved{};

        void move(HWND window, POINT point)
        {
            check_target(window, point);
            check_bool(GetCursorPos(&original));
            target = point;
            check_bool(SetCursorPos(point.x, point.y));
            moved = true;
            pump(100);
        }

        void send(HWND window, int detents) const
        {
            POINT point{};
            check_bool(GetCursorPos(&point));
            check_target(window, point);
            if (point.x != target.x || point.y != target.y) throw hresult_canceled();
            INPUT events[2]{};
            events[0].type = events[1].type = INPUT_MOUSE;
            events[0].mi.dwFlags = detents ? MOUSEEVENTF_WHEEL : MOUSEEVENTF_LEFTDOWN;
            events[0].mi.mouseData = DWORD(detents * WHEEL_DELTA);
            events[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
            UINT count = detents ? 1 : 2;
            check_bool(SendInput(count, events, sizeof(INPUT)) == count);
        }

        ~MousePosition()
        {
            POINT point{};
            if (moved && GetCursorPos(&point) && point.x == target.x && point.y == target.y)
                SetCursorPos(original.x, original.y);
        }
    };

    void gesture(HWND window, POINT from, POINT to, double pixelsPerSecond)
    {
        POINTER_TOUCH_INFO contact{};
        auto& pointer = contact.pointerInfo;
        pointer.pointerType = PT_TOUCH;
        pointer.pointerId = 1;
        auto inject = [&](POINT point, POINTER_FLAGS flags)
        {
            check_target(window, point);
            pointer.ptPixelLocation = point;
            pointer.pointerFlags = flags;
            check_bool(InjectTouchInput(1, &contact));
        };
        constexpr auto touching = POINTER_FLAG_INRANGE | POINTER_FLAG_INCONTACT;
        inject(from, POINTER_FLAG_DOWN | touching);
        try
        {
            double dx = to.x - from.x, dy = to.y - from.y;
            int steps = int(std::ceil(1000. * std::hypot(dx, dy) / (16. * pixelsPerSecond)));
            for (int i = 1; i <= steps; ++i)
            {
                pump(16);
                inject({ from.x + std::lround(dx * i / steps), from.y + std::lround(dy * i / steps) },
                    POINTER_FLAG_UPDATE | touching);
            }
            pump(steps ? 16 : 100);
            inject(to, POINTER_FLAG_UP);
        }
        catch (...)
        {
            pointer.pointerFlags = POINTER_FLAG_CANCELED | POINTER_FLAG_UP;
            InjectTouchInput(1, &contact);
            throw;
        }
    }

    struct Events
    {
        int presses{}, wheels{};
        WORD lastKey{};
    };
}

void scroll_input(HWND window, std::wstring const& input, bool horizontal,
    xaml::FrameworkElement const& root, xaml::Controls::ScrollViewer const& viewer,
    Windows::Foundation::Collections::IVector<Windows::Foundation::IInspectable> const& row)
{
    bool mouse = input == L"Mouse", touch = input == L"Touch", gamepad = input == L"Gamepad";
    auto focus = [&]
    {
        if (!viewer.Focus(xaml::FocusState::Keyboard)) throw hresult_error(E_FAIL, L"Cannot focus ScrollViewer.");
        pump(100);
        foreground(window);
    };
    viewer.IsTabStop(true);
    SetForegroundWindow(window);
    focus();
    auto offset = [&] { return horizontal ? viewer.HorizontalOffset() : viewer.VerticalOffset(); };
    auto move = [&](double value)
    {
        if (horizontal) viewer.ChangeView(value, nullptr, nullptr, true);
        else viewer.ChangeView(nullptr, value, nullptr, true);
    };
    auto events = std::make_shared<Events>();
    auto keyDown = root.PreviewKeyDown(auto_revoke, [&](auto const&, xaml::Input::KeyRoutedEventArgs const& args)
    {
        auto key = WORD(args.OriginalKey());
        events->lastKey = key;
        // Translate virtual gamepad page and line commands only after XAML
        // has routed the key to the focused viewer.
        if (!gamepad) return;
        double page = horizontal ? viewer.ViewportWidth() : viewer.ViewportHeight();
        double delta{};
        switch (key)
        {
        case VK_GAMEPAD_DPAD_DOWN: case VK_GAMEPAD_DPAD_RIGHT: delta = 16; break;
        case VK_GAMEPAD_DPAD_UP: case VK_GAMEPAD_DPAD_LEFT: delta = -16; break;
        case VK_GAMEPAD_RIGHT_TRIGGER: case VK_GAMEPAD_RIGHT_SHOULDER: delta = page; break;
        case VK_GAMEPAD_LEFT_TRIGGER: case VK_GAMEPAD_LEFT_SHOULDER: delta = -page; break;
        default: return;
        }
        args.Handled(true);
        move(offset() + delta);
    });
    auto observe = [&](xaml::RoutedEvent const& event, int Events::* field)
    {
        xaml::Input::PointerEventHandler handler = [events, field, touch](auto const&, xaml::Input::PointerRoutedEventArgs const& args)
        {
            using Device = Microsoft::UI::Input::PointerDeviceType;
            if (args.Pointer().PointerDeviceType() == (touch ? Device::Touch : Device::Mouse)) ++(events.get()->*field);
        };
        Windows::Foundation::IInspectable object{ nullptr };
        copy_from_abi(object, get_abi(handler));
        root.AddHandler(event, object, true);
        return object;
    };
    auto pressed = observe(xaml::UIElement::PointerPressedEvent(), &Events::presses);
    auto wheel = observe(xaml::UIElement::PointerWheelChangedEvent(), &Events::wheels);
    auto key = [&](WORD code, DWORD delay)
    {
        events->lastKey = 0;
        press(window, code);
        pump(delay);
        if (events->lastKey != code) throw hresult_error(E_FAIL, L"Expected a routed key event.");
    };

    RECT client{};
    check_bool(GetClientRect(window, &client));
    POINT origin{};
    check_bool(ClientToScreen(window, &origin));
    POINT center{ origin.x + client.right / 2, origin.y + client.bottom / 2 };
    double scale = root.XamlRoot().RasterizationScale();
    LONG inset = LONG(std::ceil(24 * scale));
    POINT first{ origin.x + inset, origin.y + inset };
    MousePosition cursor;
    pump(1000);
    if (mouse) cursor.move(window, first);
    if (touch) check_bool(InitializeTouchInjection(1, TOUCH_FEEDBACK_NONE));
    for (int i = 1; i <= 3; ++i)
    {
        if (mouse || touch)
        {
            auto before = events->presses;
            if (mouse) cursor.send(window, 0);
            else gesture(window, first, first, 500 * scale);
            pump(500);
            if (events->presses <= before) throw hresult_error(E_FAIL, L"Expected a routed pointer press.");
        }
        else key(gamepad ? VK_GAMEPAD_A : VK_SPACE, 500);
        row.SetAt(3, box_value(to_hstring(i)));
        root.UpdateLayout();
    }

    auto step = [&](int direction, bool page)
    {
        bool forward = direction > 0;
        if (touch)
        {
            POINT start = center, finish = center;
            LONG range = (horizontal ? client.right : client.bottom) / 2 - inset;
            if (range <= 0) throw hresult_error(E_UNEXPECTED);
            (horizontal ? start.x : start.y) += direction * range;
            if (page) (horizontal ? finish.x : finish.y) -= direction * range;
            auto before = events->presses;
            gesture(window, start, finish, (page ? 3000 : 500) * scale);
            pump(400);
            if (events->presses <= before) throw hresult_error(E_FAIL, L"Expected a routed touch gesture.");
        }
        else if (mouse)
        {
            auto before = events->wheels;
            cursor.send(window, -10 * direction);
            pump(400);
            if (events->wheels <= before) throw hresult_error(E_FAIL, L"Expected a routed wheel event.");
        }
        else if (gamepad)
        {
            if (page) key(horizontal ? (forward ? VK_GAMEPAD_RIGHT_SHOULDER : VK_GAMEPAD_LEFT_SHOULDER) :
                (forward ? VK_GAMEPAD_RIGHT_TRIGGER : VK_GAMEPAD_LEFT_TRIGGER), 400);
            else key(horizontal ? (forward ? VK_GAMEPAD_DPAD_RIGHT : VK_GAMEPAD_DPAD_LEFT) :
                (forward ? VK_GAMEPAD_DPAD_DOWN : VK_GAMEPAD_DPAD_UP), 400);
        }
        else if (page) key(forward ? VK_NEXT : VK_PRIOR, 400);
        else key(horizontal ? (forward ? VK_RIGHT : VK_LEFT) : (forward ? VK_DOWN : VK_UP), 400);
        root.UpdateLayout();
        foreground(window);
    };
    auto roundTrip = [&](int initial, bool page)
    {
        for (int direction : { initial, -initial })
        {
            auto before = offset();
            for (int i = 0; i < (page ? 10 : 5); ++i) step(direction, page);
            if ((offset() - before) * direction <= 0)
                throw hresult_error(E_FAIL, L"Input did not scroll the viewport in the expected direction.");
        }
    };
    for (int initial : { 1, -1 })
    {
        focus();
        // Home and End operate on the vertical axis of a ScrollViewer.
        if (horizontal) move(initial > 0 ? 0. : viewer.ScrollableWidth());
        else key(initial > 0 ? VK_HOME : VK_END, 400);
        root.UpdateLayout();
        if (!mouse) roundTrip(initial, false);
        if (mouse || touch || gamepad || !horizontal) roundTrip(initial, true);
    }
    root.RemoveHandler(xaml::UIElement::PointerPressedEvent(), pressed);
    root.RemoveHandler(xaml::UIElement::PointerWheelChangedEvent(), wheel);
}
