// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/WebView2/WebView2.h"
#include "xaml/Microsoft.UI.Xaml.Controls/WebView2/WebView2Interop.h"
#include <winrt/Microsoft.UI.Input.DragDrop.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.DragDrop.h>
#include <shobjidl_core.h>
#include <wrl/event.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        namespace winrtsystem = winrt::Windows::System;
        using Point = winrt::Windows::Foundation::Point;

        LPARAM PackIntoWin32StylePointerArgs_lparam(
            const UINT message,
            const Input::PointerRoutedEventArgs& args, Point point)
        {
            // These are the same for WM_POINTER and WM_MOUSE based events
            // Pointer: https://msdn.microsoft.com/en-us/ie/hh454929(v=vs.80)
            // Mouse: https://docs.microsoft.com/en-us/windows/desktop/inputdev/wm-mousemove
            LPARAM lParam = MAKELPARAM((signed int)(point.X), (signed int)(point.Y));
            return lParam;
        }

        WPARAM PackIntoWin32StyleMouseArgs_wparam(
            const UINT message,
            const Input::PointerRoutedEventArgs& args, UI::Input::PointerPoint pointerPoint)
        {
            WORD lowWord = 0x0;       // unsigned modifier flags
            short highWord = 0x0;     // signed wheel delta

            winrtsystem::VirtualKeyModifiers modifiers(args.KeyModifiers());

            // can support cases like Ctrl|Alt + Scroll where Alt will be ignored and it will be treated as Ctrl + Scroll
            if (static_cast<int>(modifiers) & static_cast<int>(winrtsystem::VirtualKeyModifiers::Control))
            {
                lowWord |= MK_CONTROL;
            }
            if (static_cast<int>(modifiers) & static_cast<int>(winrtsystem::VirtualKeyModifiers::Shift))
            {
                lowWord |= MK_SHIFT;
            }

            UI::Input::PointerPointProperties properties{ pointerPoint.Properties() };

            if (properties.IsLeftButtonPressed())
            {
                lowWord |= MK_LBUTTON;
            }
            if (properties.IsRightButtonPressed())
            {
                lowWord |= MK_RBUTTON;
            }
            if (properties.IsMiddleButtonPressed())
            {
                lowWord |= MK_MBUTTON;
            }
            if (properties.IsXButton1Pressed())
            {
                lowWord |= MK_XBUTTON1;
            }
            if (properties.IsXButton2Pressed())
            {
                lowWord |= MK_XBUTTON2;
            }

            // Mouse wheel : https://docs.microsoft.com/en-us/windows/desktop/inputdev/wm-mousewheel
            if (message == WM_MOUSEWHEEL || message == WM_MOUSEHWHEEL)
            {
                // Wheel deltas are in WHEEL_DELTA units, independent of DPI.
                highWord = static_cast<short>(properties.MouseWheelDelta());
            }
            else if (message == WM_XBUTTONDOWN || message == WM_XBUTTONUP)
            {
                // highWord Specifies which of the two XButtons is referenced by the message
                UI::Input::PointerUpdateKind pointerUpdateKind{ properties.PointerUpdateKind() };
                if (pointerUpdateKind == UI::Input::PointerUpdateKind::XButton1Pressed ||
                    pointerUpdateKind == UI::Input::PointerUpdateKind::XButton1Released)
                {
                    highWord |= XBUTTON1;
                }
                else if (pointerUpdateKind == UI::Input::PointerUpdateKind::XButton2Pressed ||
                         pointerUpdateKind == UI::Input::PointerUpdateKind::XButton2Released)
                {
                    highWord |= XBUTTON2;
                }
            }

            WPARAM wParam = MAKEWPARAM(lowWord, highWord);
            return wParam;
        }

        namespace transfer = winrt::Windows::ApplicationModel::DataTransfer;
        using Operation = transfer::DataPackageOperation;
        using Modifiers = transfer::DragDrop::DragDropModifiers;

        Operation operations(DWORD effect)
        {
            Operation result{};
            if (effect & DROPEFFECT_COPY) result |= Operation::Copy;
            if (effect & DROPEFFECT_MOVE) result |= Operation::Move;
            if (effect & DROPEFFECT_LINK) result |= Operation::Link;
            return result;
        }
    }

#define WINUI_XAML_FROM_WEBVIEW2INPUT_1
#include "xaml/Microsoft.UI.Xaml.Controls/WebView2/WebView2.cpp"
#undef WINUI_XAML_FROM_WEBVIEW2INPUT_1

#define WINUI_XAML_FROM_WEBVIEW2INPUT_2
#include "xaml/Microsoft.UI.Xaml.Controls/WebView2/WebView2.cpp"
#undef WINUI_XAML_FROM_WEBVIEW2INPUT_2
}
