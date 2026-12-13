// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/WebView2/WebView2.mux.h"
#include "controls/WebView2/WebView2Interop.mux.h"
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
    }

    void WebView2::class_PointerPressed(const PointerArgs& args)
    {
        if (!m_coreWebViewCompositionController) return;
        // Chromium receives WM_MOUSE messages for mouse and WM_POINTER for touch and pen.
        UI::Input::PointerDeviceType deviceType{ args.Pointer().PointerDeviceType() };
        UI::Input::PointerPoint pointerPoint{ args.GetCurrentPoint(self()) };
        UINT message = 0x0;

        if (deviceType == UI::Input::PointerDeviceType::Mouse)
        {
            // WebView takes mouse capture to avoid missing pointer released events that occur outside of the element that
            // end pointer pressed state inside the webview. Example, scrollbar is being used and mouse is moved out
            // of webview bounds before being released, the webview will miss the released event and upon reentry into
            // the webview, the mouse will still cause the scrollbar to move as if selected.
            m_hasMouseCapture = this->CapturePointer(args.Pointer());

            UI::Input::PointerPointProperties properties{ pointerPoint.Properties() };
            if (properties.IsLeftButtonPressed())
            {
                // Double Click is working as well with this code, presumably by being recognized on browser side from WM_LBUTTONDOWN/ WM_LBUTTONUP
                message = WM_LBUTTONDOWN;
                m_isLeftMouseButtonPressed = true;
            }
            else if (properties.IsMiddleButtonPressed())
            {
                message = WM_MBUTTONDOWN;
                m_isMiddleMouseButtonPressed = true;
            }
            else if (properties.IsRightButtonPressed())
            {
                message = WM_RBUTTONDOWN;
                m_isRightMouseButtonPressed = true;
            }
            else if (properties.IsXButton1Pressed())
            {
                message = WM_XBUTTONDOWN;
                m_isXButton1Pressed = true;
            }
            else if (properties.IsXButton2Pressed())
            {
                message = WM_XBUTTONDOWN;
                m_isXButton2Pressed = true;
            }
            else
            {
                if (m_hasMouseCapture) ReleasePointerCapture(args.Pointer());
                return;
            }
        }
        else if (deviceType == UI::Input::PointerDeviceType::Touch)
        {
            message = WM_POINTERDOWN;

            int32_t id = pointerPoint.PointerId();
            m_hasTouchCapture[id] = CapturePointer(args.Pointer());
        }
        else if (deviceType == UI::Input::PointerDeviceType::Pen)
        {
            message = WM_POINTERDOWN;
            m_hasPenCapture = this->CapturePointer(args.Pointer());
        }

        // Since OnXamlPointerMessage() will mark the args handled, Xaml FocusManager will ignore
        // this Pressed event when it bubbles up to the XamlRoot, not setting focus as expected.
        // Thus, we need to manually set Xaml Focus (Pointer) on WebView2 here.

        if (IsTabStop() == true)
        {
            Focus(Xaml::FocusState::Pointer);
        }

        OnXamlPointerMessage(message, args);
    }

    void WebView2::class_PointerReleased(const PointerArgs& args)
    {
        if (!m_coreWebViewCompositionController) return;
        // Chromium receives WM_MOUSE messages for mouse and WM_POINTER for touch and pen.
        UI::Input::PointerDeviceType deviceType{ args.Pointer().PointerDeviceType() };
        UI::Input::PointerPoint pointerPoint{ args.GetCurrentPoint(self()) };
        UINT message = 0x0;

        // Get pointer id for handling multi-touch capture
        int32_t id = pointerPoint.PointerId();

        if (deviceType == UI::Input::PointerDeviceType::Mouse)
        {
            if (m_isLeftMouseButtonPressed)
            {
                message = WM_LBUTTONUP;
                m_isLeftMouseButtonPressed = false;
            }
            else if (m_isMiddleMouseButtonPressed)
            {
                message = WM_MBUTTONUP;
                m_isMiddleMouseButtonPressed = false;
            }
            else if (m_isRightMouseButtonPressed)
            {
                message = WM_RBUTTONUP;
                m_isRightMouseButtonPressed = false;
            }
            else if (m_isXButton1Pressed)
            {
                message = WM_XBUTTONUP;
                m_isXButton1Pressed = false;
            }
            else if (m_isXButton2Pressed)
            {
                message = WM_XBUTTONUP;
                m_isXButton2Pressed = false;
            }
            else
            {
                // It is not guaranteed that we will get a PointerPressed before PointerReleased.
                // For example, the mouse can be pressed in the space next to a webview, dragged
                // into the webview, and then released. This is a valid case and should not crash.
                // Because we can't always know what button was pressed before a release, we can't
                // forward this message on to CoreWebView2.
                return;
            }

            if (m_hasMouseCapture)
            {
                this->ReleasePointerCapture(args.Pointer());
                m_hasMouseCapture = false;
            }
        }
        else
        {
            if (m_hasTouchCapture.count(id) > 0)
            {
                this->ReleasePointerCapture(args.Pointer());
                m_hasTouchCapture.erase(id);
            }

            if (m_hasPenCapture)
            {
                this->ReleasePointerCapture(args.Pointer());
                m_hasPenCapture = false;
            }

            message = WM_POINTERUP;
        }

        OnXamlPointerMessage(message, args);
    }

    void WebView2::class_PointerMoved(const PointerArgs& args)
    {
        if (!m_coreWebViewCompositionController) return;
        // Capture pointer point to be used in StartAsync later
        m_lastPointerPoint = args.GetCurrentPoint(self());

        // Chromium receives WM_MOUSE messages for mouse and WM_POINTER for touch and pen.
        UI::Input::PointerDeviceType deviceType{ args.Pointer().PointerDeviceType() };
        UINT message = deviceType == UI::Input::PointerDeviceType::Mouse ? WM_MOUSEMOVE : WM_POINTERUPDATE;
        OnXamlPointerMessage(message, args);
    }

    void WebView2::class_PointerWheelChanged(const PointerArgs& args)
    {
        if (!m_coreWebViewCompositionController) return;
        // Chromium receives WM_MOUSE messages for mouse and WM_POINTER for touch and pen.
        UI::Input::PointerDeviceType deviceType{ args.Pointer().PointerDeviceType() };
        UI::Input::PointerPoint pointerPoint{ args.GetCurrentPoint(self()) };
        UI::Input::PointerPointProperties properties{ pointerPoint.Properties() };
        UINT message;

        if (deviceType == UI::Input::PointerDeviceType::Mouse)
        {
            message = properties.IsHorizontalMouseWheel() ? WM_MOUSEHWHEEL : WM_MOUSEWHEEL;
        }
        else
        {
            message = WM_POINTERWHEEL;
        }
        OnXamlPointerMessage(message, args);
    }

    void WebView2::class_PointerExited(const PointerArgs& args)
    {
        if (!m_coreWebViewCompositionController) return;
        UI::Input::PointerDeviceType deviceType{ args.Pointer().PointerDeviceType() };
        UINT message;

        if (deviceType == UI::Input::PointerDeviceType::Mouse)
        {
            if (m_hasMouseCapture)
            {
                // WM_MOUSELEAVE should not fire while we have capture, since doing so
                // will cancel capture in the WebView.
                m_isMouseLeaveNeeded = true;
                return;
            }

            message = WM_MOUSELEAVE;
            ResetMouseInputState();
        }
        else
        {
            message = WM_POINTERLEAVE;
        }

        OnXamlPointerMessage(message, args);
    }

    void WebView2::class_PointerEntered(const PointerArgs& args)
    {
        if (!m_coreWebViewCompositionController) return;
        UI::Input::PointerDeviceType deviceType{ args.Pointer().PointerDeviceType() };

        if (deviceType != UI::Input::PointerDeviceType::Mouse) //mouse does not have an equivalent pointer_entered event, so only handling pen/touch
        {
            OnXamlPointerMessage(WM_POINTERENTER, args);
        }
        else
        {
            // If there was a queued MouseLeave, clear it now that the mouse has re-entered.
            m_isMouseLeaveNeeded = false;
        }
    }

    void WebView2::class_PointerCanceled(const PointerArgs& args)
    {
        if (!m_coreWebViewCompositionController) return;
        ResetPointerHelper(args);
    }

    void WebView2::class_PointerCaptureLost(const PointerArgs& args)
    {
        if (!m_coreWebViewCompositionController) return;
        ResetPointerHelper(args);
    }

    void WebView2::ResetPointerHelper(const Input::PointerRoutedEventArgs& args)
    {
        UI::Input::PointerDeviceType deviceType{ args.Pointer().PointerDeviceType() };

        if (deviceType == UI::Input::PointerDeviceType::Mouse)
        {
            m_hasMouseCapture = false;
            ResetMouseInputState();
            if (m_isMouseLeaveNeeded)
            {
                m_isMouseLeaveNeeded = false;
                SendMouseLeave();
            }
        }
        else if (deviceType == UI::Input::PointerDeviceType::Touch)
        {
            // Get pointer id for handling multi-touch capture
            UI::Input::PointerPoint logicalPointerPoint{ args.GetCurrentPoint(self()) };
            int32_t id = logicalPointerPoint.PointerId();
            if (m_hasTouchCapture.count(id) > 0)
            {
                m_hasTouchCapture.erase(id);
            }
        }
        else if (deviceType == UI::Input::PointerDeviceType::Pen)
        {
            m_hasPenCapture = false;
        }
    }

    void WebView2::SendMouseLeave()
    {
        if (!m_coreWebView || !m_coreWebViewCompositionController)
        {
            // nothing to forward input to
            return;
        }

        while_open([&] { m_coreWebViewCompositionController.SendMouseInput(
            web::CoreWebView2MouseEventKind{ static_cast<web::CoreWebView2MouseEventKind>(WM_MOUSELEAVE) },
            web::CoreWebView2MouseEventVirtualKeys{ static_cast<web::CoreWebView2MouseEventVirtualKeys>(0) },
            0,
            Point{ 0, 0 }); });
    }

    void WebView2::FillPointerPenInfo(const UI::Input::PointerPoint& inputPt, web::CoreWebView2PointerInfo outputPt)
    {
        UI::Input::PointerPointProperties inputProperties{ inputPt.Properties() };

        UINT32 outputPt_penFlags{ PEN_FLAG_NONE };
        if (inputProperties.IsBarrelButtonPressed())
        {
            outputPt_penFlags |= PEN_FLAG_BARREL;
        }
        if (inputProperties.IsInverted())
        {
            outputPt_penFlags |= PEN_FLAG_INVERTED;
        }
        if (inputProperties.IsEraser())
        {
            outputPt_penFlags |= PEN_FLAG_ERASER;
        }
        outputPt.PenFlags(outputPt_penFlags);

        outputPt.PenMask(PEN_MASK_PRESSURE | PEN_MASK_ROTATION | PEN_MASK_TILT_X | PEN_MASK_TILT_Y);
        outputPt.PenPressure(static_cast<uint32_t>(inputProperties.Pressure() * 1024));
        outputPt.PenRotation(static_cast<uint32_t>(inputProperties.Twist()));
        outputPt.PenTiltX(static_cast<int32_t>(inputProperties.XTilt()));
        outputPt.PenTiltY(static_cast<int32_t>(inputProperties.YTilt()));
    }

    void WebView2::FillPointerTouchInfo(const UI::Input::PointerPoint& inputPt, web::CoreWebView2PointerInfo outputPt)
    {
        UI::Input::PointerPointProperties inputProperties{ inputPt.Properties() };

        outputPt.TouchFlags(TOUCH_FLAG_NONE);
        outputPt.TouchMask(TOUCH_MASK_CONTACTAREA | TOUCH_MASK_ORIENTATION | TOUCH_MASK_PRESSURE);

        auto touchContact = ScaleRectToPhysicalPixels(inputProperties.ContactRect());
        outputPt.TouchContact(touchContact);
        outputPt.TouchContactRaw(touchContact);

        outputPt.TouchOrientation(static_cast<uint32_t>(inputProperties.Orientation()));
        outputPt.TouchPressure(static_cast<uint32_t>(inputProperties.Pressure() * 1024));
    }

    void WebView2::FillPointerInfo(const UI::Input::PointerPoint& inputPt, web::CoreWebView2PointerInfo outputPt, const Input::PointerRoutedEventArgs& args)
    {
        UI::Input::PointerPointProperties inputProperties{ inputPt.Properties() };

        UI::Input::PointerDeviceType deviceType{ inputPt.PointerDeviceType() };

        if (deviceType == UI::Input::PointerDeviceType::Pen)
        {
            outputPt.PointerKind(PT_PEN);
        }
        else if (deviceType == UI::Input::PointerDeviceType::Touch)
        {
            outputPt.PointerKind(PT_TOUCH);
        }

        outputPt.PointerId(args.Pointer().PointerId());
        outputPt.FrameId(inputPt.FrameId());
        outputPt.PointerFlags(GetPointerFlags(inputPt));

        auto pixelLocation = ScalePointToPhysicalPixels(inputPt.Position());
        outputPt.PixelLocation(pixelLocation);
        outputPt.PixelLocationRaw(pixelLocation);

        // HIMETRIC units are hundredths of a millimeter.
        const float units = 2540.0f / 96.0f;
        Point himetric{ inputPt.Position().X * units, inputPt.Position().Y * units };
        outputPt.HimetricLocation(himetric);
        outputPt.HimetricLocationRaw(himetric);

        outputPt.Time(static_cast<uint32_t>(inputPt.Timestamp() / 1000)); //microsecond to millisecond conversion (for tick count)
        outputPt.HistoryCount(args.GetIntermediatePoints(self()).Size());

        LARGE_INTEGER lpFrequency{};
        if (QueryPerformanceFrequency(&lpFrequency))
        {
            auto scale = 1000000;
            auto frequency = lpFrequency.QuadPart;
            const auto stamp = inputPt.Timestamp();
            outputPt.PerformanceCount((stamp / scale) * frequency + ((stamp % scale) * frequency) / scale);
        }

        outputPt.ButtonChangeKind(static_cast<int32_t>(inputProperties.PointerUpdateKind()));
    }

    uint32_t WebView2::GetPointerFlags(const UI::Input::PointerPoint& inputPt)
    {
        UI::Input::PointerPointProperties inputProperties{ inputPt.Properties() };
        UI::Input::PointerDeviceType deviceType{ inputPt.PointerDeviceType() };
        uint32_t pointerFlags{ POINTER_FLAG_NONE };

        if (deviceType == UI::Input::PointerDeviceType::Touch)
        {
            if (inputPt.IsInContact())
            {
                pointerFlags |= POINTER_FLAG_INCONTACT;
                pointerFlags |= POINTER_FLAG_FIRSTBUTTON;
            }

            if (inputProperties.PointerUpdateKind() == UI::Input::PointerUpdateKind::LeftButtonPressed)
            {
                pointerFlags |= POINTER_FLAG_NEW;
            }
        }
        else if (deviceType == UI::Input::PointerDeviceType::Pen)
        {
            if (inputPt.IsInContact())
            {
                pointerFlags |= POINTER_FLAG_INCONTACT;

                if (!inputProperties.IsBarrelButtonPressed())
                {
                    pointerFlags |= POINTER_FLAG_FIRSTBUTTON;
                }
                else
                {
                    pointerFlags |= POINTER_FLAG_SECONDBUTTON;
                }
            } // POINTER_FLAG_NEW is currently omitted for pen input
        }

        if (inputProperties.IsInRange()) { pointerFlags |= POINTER_FLAG_INRANGE; }
        if (inputProperties.IsPrimary()) { pointerFlags |= POINTER_FLAG_PRIMARY; }
        if (inputProperties.IsCanceled()) { pointerFlags |= POINTER_FLAG_CANCELED; }
        if (inputProperties.TouchConfidence()) { pointerFlags |= POINTER_FLAG_CONFIDENCE; }
        if (inputProperties.PointerUpdateKind() == UI::Input::PointerUpdateKind::LeftButtonPressed) { pointerFlags |= POINTER_FLAG_DOWN; }
        if (inputProperties.PointerUpdateKind() == UI::Input::PointerUpdateKind::LeftButtonReleased) { pointerFlags |= POINTER_FLAG_UP; }
        if (inputProperties.PointerUpdateKind() == UI::Input::PointerUpdateKind::Other) { pointerFlags |= POINTER_FLAG_UPDATE; }

        return pointerFlags;
    }

    WebView2::Rect WebView2::ScaleRectToPhysicalPixels(Rect inputRect)
    {
        float xVal = inputRect.X * m_rasterizationScale;
        float yVal = inputRect.Y * m_rasterizationScale;
        float width = inputRect.Width * m_rasterizationScale;
        float height = inputRect.Height * m_rasterizationScale;

        return Rect(xVal, yVal, width, height);
    }

    WebView2::Point WebView2::ScalePointToPhysicalPixels(Point inputPoint)
    {
        return Point(inputPoint.X * m_rasterizationScale, inputPoint.Y * m_rasterizationScale);
    }

    void WebView2::OnXamlPointerMessage(UINT message, const Input::PointerRoutedEventArgs& args)
    {
        // Set Handled to prevent ancestor actions such as ScrollViewer taking focus on PointerPressed/PointerReleased.
        args.Handled(true);

        if (!m_coreWebView || !m_coreWebViewCompositionController)
        {
            // nothing to forward input to
            return;
        }

        UI::Input::PointerPoint logicalPointerPoint{ args.GetCurrentPoint(self()) };
        Point logicalPoint{ logicalPointerPoint.Position() };
        Point physicalPoint = ScalePointToPhysicalPixels(logicalPoint);
        UI::Input::PointerDeviceType deviceType{ args.Pointer().PointerDeviceType() };

        if (deviceType == UI::Input::PointerDeviceType::Mouse)
        {
            if (message == WM_MOUSELEAVE)
            {
                while_open([&] { m_coreWebViewCompositionController.SendMouseInput(
                    web::CoreWebView2MouseEventKind{ static_cast<web::CoreWebView2MouseEventKind>(message) },
                    web::CoreWebView2MouseEventVirtualKeys{ static_cast<web::CoreWebView2MouseEventVirtualKeys>(0) },
                    0,
                    Point{ 0, 0 }); });
            }
            else
            {
                const LPARAM l_param = PackIntoWin32StylePointerArgs_lparam(message, args, physicalPoint);
                const WPARAM w_param = PackIntoWin32StyleMouseArgs_wparam(message, args, logicalPointerPoint);

                POINT coords_win32{};
                POINTSTOPOINT(coords_win32, l_param);
                Point coords{ static_cast<float>(coords_win32.x), static_cast<float>(coords_win32.y) };

                // mouse data is nonzero for mouse wheel scrolling and XBUTTON events
                DWORD mouse_data = 0;
                if (message == WM_MOUSEWHEEL || message == WM_MOUSEHWHEEL)
                {
                    mouse_data = GET_WHEEL_DELTA_WPARAM(w_param);
                }
                else if (message == WM_XBUTTONDOWN || message == WM_XBUTTONUP || message == WM_XBUTTONDBLCLK)
                {
                    mouse_data = GET_XBUTTON_WPARAM(w_param);
                }

                while_open([&] { m_coreWebViewCompositionController.SendMouseInput(
                    web::CoreWebView2MouseEventKind{ static_cast<web::CoreWebView2MouseEventKind>(message) },
                    web::CoreWebView2MouseEventVirtualKeys{ static_cast<web::CoreWebView2MouseEventVirtualKeys>(GET_KEYSTATE_WPARAM(w_param)) },
                    mouse_data,
                    coords); });
            }
        }
        else if ((deviceType == UI::Input::PointerDeviceType::Touch) ||
                    (deviceType == UI::Input::PointerDeviceType::Pen))
        {
            const UI::Input::PointerPoint inputPt{ args.GetCurrentPoint(self()) };
            web::CoreWebView2PointerInfo outputPt = m_coreWebViewEnvironment.CreateCoreWebView2PointerInfo();

            if (deviceType == UI::Input::PointerDeviceType::Pen)
            {
                FillPointerPenInfo(inputPt, outputPt);
            }
            else if (deviceType == UI::Input::PointerDeviceType::Touch)
            {
                FillPointerTouchInfo(inputPt, outputPt);
            }

            FillPointerInfo(inputPt, outputPt, args);

            while_open([&] { m_coreWebViewCompositionController.SendPointerInput(
                web::CoreWebView2PointerEventKind{ static_cast<web::CoreWebView2PointerEventKind>(message) },
                outputPt); });
        }
    }

    void WebView2::ResetMouseInputState()
    {
        m_isLeftMouseButtonPressed = false;
        m_isMiddleMouseButtonPressed = false;
        m_isRightMouseButtonPressed = false;
        m_isXButton1Pressed = false;
        m_isXButton2Pressed = false;
    }

    namespace
    {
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

    void WebView2::route_drag(DragArgs const& args, Drag drag)
    {
        if (!m_coreWebViewCompositionController) return;
        auto interop = m_coreWebViewCompositionController.try_as<ICoreWebView2CompositionControllerInterop2>();
        if (!interop) return;
        DWORD keys{}, effect{};
        auto flags = args.Modifiers();
        if ((flags & Modifiers::LeftButton) != Modifiers::None) keys |= MK_LBUTTON;
        if ((flags & Modifiers::MiddleButton) != Modifiers::None) keys |= MK_MBUTTON;
        if ((flags & Modifiers::RightButton) != Modifiers::None) keys |= MK_RBUTTON;
        if ((flags & Modifiers::Shift) != Modifiers::None) keys |= MK_SHIFT;
        if ((flags & Modifiers::Control) != Modifiers::None) keys |= MK_CONTROL;
        if ((flags & Modifiers::Alt) != Modifiers::None) keys |= MK_ALT;
        auto allowed = args.AllowedOperations();
        if ((allowed & Operation::Copy) != Operation::None) effect |= DROPEFFECT_COPY;
        if ((allowed & Operation::Move) != Operation::None) effect |= DROPEFFECT_MOVE;
        if ((allowed & Operation::Link) != Operation::None) effect |= DROPEFFECT_LINK;
        auto point = ScalePointToPhysicalPixels(args.GetPosition(self()));
        POINT location{ LONG(point.X), LONG(point.Y) };
        while_open([&]
        {
            if (drag == Drag::Over) check_hresult(interop->DragOver(keys, location, &effect));
            else
            {
                auto data = args.DataView().try_as<::IDataObject>();
                if (!data) return;
                if (drag == Drag::Enter) check_hresult(interop->DragEnter(data.get(), keys, location, &effect));
                else check_hresult(interop->Drop(data.get(), keys, location, &effect));
            }
            args.AcceptedOperation(operations(effect));
        });
    }

    void WebView2::class_DragEnter(DragArgs const& args) { route_drag(args, Drag::Enter); }
    void WebView2::class_DragOver(DragArgs const& args) { route_drag(args, Drag::Over); }
    void WebView2::class_Drop(DragArgs const& args) { route_drag(args, Drag::Drop); }

    void WebView2::class_DragLeave(DragArgs const&)
    {
        if (auto interop = m_coreWebViewCompositionController.try_as<ICoreWebView2CompositionControllerInterop2>())
            while_open([&] { check_hresult(interop->DragLeave()); });
    }

    void WebView2::register_drag()
    {
        auto interop = m_coreWebViewCompositionController.try_as<ICoreWebView2CompositionControllerInterop3>();
        if (!interop) return;
        auto handler = ::Microsoft::WRL::Callback<ICoreWebView2DragStartingEventHandler>(
            [weak = get_weak()](ICoreWebView2CompositionController*, ICoreWebView2DragStartingEventArgs* args) noexcept -> HRESULT
            {
                try
                {
                    auto view = weak.get();
                    if (!view || !view->m_lastPointerPoint || !args) return S_OK;
                    auto point = view->m_lastPointerPoint;
                    com_ptr<::IDataObject> data;
                    check_hresult(args->get_Data(data.put()));
                    DWORD effects{};
                    check_hresult(args->get_AllowedDropEffects(&effects));
                    UI::Input::DragDrop::DragOperation drag;
                    auto provider = drag.Data().try_as<::IDataObjectProvider>();
                    if (!provider || !data) return S_OK;
                    check_hresult(provider->SetDataObject(data.get()));
                    drag.AllowedOperations(operations(effects));
                    drag.DragUIContentMode(UI::Input::DragDrop::DragUIContentMode::Deferred);
                    auto operation = drag.StartAsync(nullptr, point);
                    check_hresult(args->put_Handled(TRUE));
                    operation.Completed([](auto const& completed, auto) { completed.Close(); });
                    return S_OK;
                }
                catch (...) { return to_hresult(); }
            });
        EventRegistrationToken token{};
        if (SUCCEEDED(interop->add_DragStarting(handler.Get(), &token))) dragToken.value = token.value;
    }

    void WebView2::revoke_drag() noexcept
    {
        if (dragToken.value)
        {
            if (auto interop = m_coreWebViewCompositionController.try_as<ICoreWebView2CompositionControllerInterop3>())
                interop->remove_DragStarting({ dragToken.value });
            dragToken = {};
        }
        m_lastPointerPoint = nullptr;
    }
}
