// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_WEBVIEW2AUTOMATIONPEER)
    WebView2::Peer WebView2::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::WebView2AutomationPeer>(get_strong().as<Controls::WebView2>());
    }

    com_ptr<::IUnknown> WebView2::provider(HWND window)
    {
        com_ptr<::IUnknown> result;
        if (!m_coreWebViewCompositionController) return result;
        while_open([&]
        {
            if (window)
            {
                auto environment = m_coreWebViewEnvironment.as<ICoreWebView2EnvironmentInterop>();
                auto hr = environment->GetAutomationProviderForWindow(window, result.put());
                if (hr != UIA_E_ELEMENTNOTAVAILABLE) check_hresult(hr);
            }
            else
            {
                auto interop = m_coreWebViewCompositionController.as<ICoreWebView2CompositionControllerInterop>();
                check_hresult(interop->get_AutomationProvider(result.put()));
            }
        });
        return result;
    }
#elif defined(WINUI_XAML_FROM_WEBVIEW2HOST)
    HWND WebView2::parent_window()
    {
        if (auto owner = host(); owner && owner->window) return owner->window;
        if (auto core = winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread())
        {
            HWND window{};
            check_hresult(core.as<::ICoreWindowInterop>()->get_WindowHandle(&window));
            if (window) return window;
        }
        // EnsureCoreWebView2Async is legal before attachment to a XamlRoot.
        if (!temporary)
            temporary = check_pointer(CreateWindowExW(0, L"STATIC", L"WebView2 Temporary Parent",
                WS_OVERLAPPED, 0, 0, 0, 0, nullptr, nullptr, nullptr, nullptr));
        return temporary;
    }

    void WebView2::attach()
    {
        if (!controller || !IsLoaded() || closed) return;
        auto current = XamlRoot();
        auto window = parent_window();
        if (placement && placement->root.get() == current && window == parentWindow)
        {
            synchronize();
            return;
        }
        detach(false);
        if (window != parentWindow)
        {
            controller.ParentWindow(web::CoreWebView2ControllerWindowReference::CreateFromWindowHandle(
                reinterpret_cast<uint64_t>(window)));
            parentWindow = window;
            if (temporary && temporary != window) DestroyWindow(std::exchange(temporary, nullptr));
        }

        auto state = std::make_shared<Placement>();
        state->root = current;
        state->create(Preview::GetElementVisual(self()).Compositor(), window);
        auto interop = m_coreWebViewCompositionController.as<ICoreWebView2CompositionControllerInterop>();
        check_hresult(interop->put_RootVisualTarget(state->target.get()));
        placement = state;
        try
        {
            if (state->device) check_hresult(state->device->Commit());
            if (state->visual) Preview::SetElementChildVisual(self(), state->visual);
            auto weak = get_weak();
            state->rootChanged = current.Changed(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto view = weak.get()) view->synchronize();
            });
            auto refresh = [weak, queue = DispatcherQueue()](auto const&, auto const&)
            {
                if (queue) queue.TryEnqueue([weak]
                {
                    if (auto view = weak.get())
                    {
                        view->update_background();
                        view->synchronize();
                    }
                });
            };
            state->scaleChanged = state->ui.TextScaleFactorChanged(auto_revoke, refresh);
            state->contrastChanged = state->accessibility.HighContrastChanged(auto_revoke, refresh);
            state->frame = Frames::Rendered([weak](auto const&, auto const&)
            {
                if (auto view = weak.get()) view->synchronize();
            });
            update_background();
            synchronize();
        }
        catch (...)
        {
            detach(false);
            throw;
        }
    }

    void WebView2::detach(bool final)
    {
        auto state = std::exchange(placement, {});
        if (!state) return;
        if (controller) while_open([&] { controller.IsVisible(false); });
        if (auto interop = m_coreWebViewCompositionController.try_as<ICoreWebView2CompositionControllerInterop>())
            interop->put_RootVisualTarget(nullptr);
        if (!final && state->visual && Preview::GetElementChildVisual(self()) == state->visual)
            Preview::SetElementChildVisual(self(), nullptr);
    }

    void WebView2::update_background()
    {
        if (!placement) return;
        auto highContrast = placement->accessibility.HighContrast();
        Color color = ActualTheme() == Xaml::ElementTheme::Dark ? Color{ 255, 32, 32, 32 } : Color{ 255, 243, 243, 243 };
        if (highContrast)
        {
            auto system = GetSysColor(COLOR_WINDOW);
            color = { 255, GetRValue(system), GetGValue(system), GetBValue(system) };
        }
        if (auto value = resource(highContrast ? L"SystemColorWindowColor" : L"SolidBackgroundFillColorBase"))
            color = unbox_value_or<Color>(*value, color);
#if __has_include(<CppWinrtContentExternalOutputLinkHelper.h>)
        placement->output.BackgroundColor(color);
#else
        auto sprite = placement->visual.as<UI::Composition::SpriteVisual>();
        if (DefaultBackgroundColor().A == 0) color = {};
        sprite.Brush(sprite.Compositor().CreateColorBrush(color));
#endif
    }

    void WebView2::synchronize()
    {
        auto state = placement;
        auto current = XamlRoot();
        if (!state || !controller || !current || !IsLoaded()) return;
        while_open([&]
        {
            m_rasterizationScale = static_cast<float>(current.RasterizationScale());
            const auto scale = m_rasterizationScale * state->ui.TextScaleFactor();
            if (state->scale != scale)
            {
                controller.RasterizationScale(scale);
                state->scale = scale;
            }

            auto position = world_transform().TransformPoint({ 0, 0 });
            auto size = RenderSize();
            auto px = [this](float value) { return std::ceil(value * m_rasterizationScale); };
            Rect area{ px(position.x), px(position.y), px(size.Width), px(size.Height) };
            if (area != state->pixels)
            {
                controller.Bounds(area);
                if (state->child)
                    SetWindowPos(state->child, nullptr, int(area.X), int(area.Y), int(area.Width), int(area.Height),
                        SWP_NOZORDER | SWP_NOACTIVATE);
                state->pixels = area;
            }
            if (state->visual)
            {
                const auto inverse = 1.f / m_rasterizationScale;
                state->visual.Size({ size.Width * m_rasterizationScale, size.Height * m_rasterizationScale });
                state->visual.Scale({ inverse, inverse, 1.f });
            }

            POINT origin{};
            if (ClientToScreen(parentWindow, &origin) && (state->origin.x != origin.x || state->origin.y != origin.y))
            {
                state->origin = origin;
                controller.NotifyParentWindowPositionChanged();
            }

            bool visible = current.IsHostVisible();
            RECT viewport{ LONG(area.X), LONG(area.Y), LONG(area.X + area.Width), LONG(area.Y + area.Height) };
            for (auto item = self(); visible && item; item = node(item).visual_parent())
            {
                visible = item.Visibility() == Xaml::Visibility::Visible;
                if (!state->child) continue;
                // A native target does not inherit the visual tree's clips.
                // Constrain it to the same viewport when scrolling.
                if (item.Opacity() <= 0) visible = false;
                auto& entry = node(item);
                if (auto clip = entry.local_clip())
                {
                    auto transform = entry.world_transform();
                    auto left = clip->X, right = left + clip->Width;
                    auto top = clip->Y, bottom = top + clip->Height;
                    auto a = transform.TransformPoint({ left, top });
                    auto b = transform.TransformPoint({ left, bottom });
                    auto c = transform.TransformPoint({ right, top });
                    auto d = transform.TransformPoint({ right, bottom });
                    RECT limit{ LONG(px(std::min({ a.x, b.x, c.x, d.x }))), LONG(px(std::min({ a.y, b.y, c.y, d.y }))),
                        LONG(px(std::max({ a.x, b.x, c.x, d.x }))), LONG(px(std::max({ a.y, b.y, c.y, d.y }))) };
                    if (!IntersectRect(&viewport, &viewport, &limit)) visible = false;
                }
            }
            if (visible && state->child)
            {
                OffsetRect(&viewport, -int(area.X), -int(area.Y));
                if (!state->clip || !EqualRect(&viewport, &*state->clip))
                {
                    auto region = CreateRectRgnIndirect(&viewport);
                    if (region && SetWindowRgn(state->child, region, TRUE)) state->clip = viewport;
                    else if (region) DeleteObject(region);
                }
            }
            // Keep the browser running briefly during a XAML hide transition.
            if (visible || !current.IsHostVisible()) state->hideAfter.reset();
            else if (state->visible)
            {
                auto now = std::chrono::steady_clock::now();
                if (!state->hideAfter) state->hideAfter = now + std::chrono::milliseconds(200);
                if (now < *state->hideAfter && !state->child) return;
            }
            if (state->visible != visible)
            {
                state->visible = visible;
                controller.IsVisible(visible);
                if (state->child) ShowWindow(state->child, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
            }
            if (visible) move_focus();
        });
    }
#elif defined(WINUI_XAML_FROM_WEBVIEW2INPUT_1)
    void WebView2::class_PointerPressed(const PointerArgs& args)
    {
        if (!m_coreWebViewCompositionController) return;
        // Chromium receives WM_MOUSE messages for mouse and WM_POINTER for touch and pen.
        UI::Input::PointerDeviceType deviceType{ args.Pointer().PointerDeviceType() };
        UI::Input::PointerPoint pointerPoint{ args.GetCurrentPoint(self()) };
        m_lastPointerPoint = pointerPoint;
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
        }
        else
        {
            message = WM_POINTERUP;
        }

        // Host::release_capture raises PointerCaptureLost synchronously.
        // Deliver button-up before that callback can flush a queued mouse leave.
        OnXamlPointerMessage(message, args);
        bool release{};
        if (deviceType == UI::Input::PointerDeviceType::Mouse) release = std::exchange(m_hasMouseCapture, false);
        else if (deviceType == UI::Input::PointerDeviceType::Pen) release = std::exchange(m_hasPenCapture, false);
        else if (auto it = m_hasTouchCapture.find(id); it != m_hasTouchCapture.end())
        {
            release = it->second;
            m_hasTouchCapture.erase(it);
        }
        if (release) ReleasePointerCapture(args.Pointer());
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
            m_hasTouchCapture.erase(args.Pointer().PointerId());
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
#elif defined(WINUI_XAML_FROM_WEBVIEW2INPUT_2)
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
#else
#include "xaml/Microsoft.UI.Xaml.Controls/WebView2/WebView2.h"
#include "xaml/Microsoft.UI.Xaml.Controls/WebView2/CoreWebView2InitializedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include <winrt/Microsoft.Web.WebView2.Core.h>
#include <winrt/Microsoft.UI.Xaml.Documents.h>
#include <winrt/Windows.Globalization.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        constexpr auto closedMessage = L"Cannot create CoreWebView2 for Closed WebView2 element.";
        constexpr auto missingMessage = L"Failed because a valid CoreWebView2 is not present. Make sure one was created, "
            L"for example by calling EnsureCoreWebView2Async() API.";
    }

    // IAsyncAction allows one completion handler. Each concurrent Ensure call
    // waits independently and returns to its own originating apartment.
    struct WebView2::Creation
    {
        handle done{ check_pointer(CreateEventW(nullptr, TRUE, FALSE, nullptr)) };
    };

    struct WebView2::Subscriptions
    {
        web::CoreWebView2::NavigationStarting_revoker starting;
        web::CoreWebView2::NavigationCompleted_revoker completed;
        web::CoreWebView2::SourceChanged_revoker source;
        web::CoreWebView2::WebMessageReceived_revoker message;
        web::CoreWebView2::ProcessFailed_revoker failure;
        web::CoreWebView2Controller::MoveFocusRequested_revoker focus;
        web::CoreWebView2CompositionController::CursorChanged_revoker cursor;
    };

    WebView2::WebView2()
    {
        initialize(ManipulationModeDescriptor, box_value(Input::ManipulationModes::None));
        FlowDirection(Xaml::FlowDirection::LeftToRight);
        IsTabStop(true);
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get(); view && view->IsLoaded()) view->attach();
        });
        Unloaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get(); view && !view->IsLoaded()) view->detach(false);
        });
        GettingFocus([weak = get_weak()](auto const&, Input::GettingFocusEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->focusReason = FocusReason::Programmatic;
                if (args.InputDevice() == Input::FocusInputDeviceKind::Keyboard)
                {
                    if (args.Direction() == Input::FocusNavigationDirection::Next) view->focusReason = FocusReason::Next;
                    if (args.Direction() == Input::FocusNavigationDirection::Previous) view->focusReason = FocusReason::Previous;
                }
            }
        });
        ActualThemeChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->update_background();
        });
    }

    WebView2::~WebView2()
    {
        try { shutdown(true); } catch (...) {}
    }

    void WebView2::replacing(Property const& key, Object const& previous, Object const& next)
    {
        if ((&key == &CanGoBackDescriptor || &key == &CanGoForwardDescriptor) && !writingHistory)
            throw hresult_invalid_argument();
        if (&key == &ManipulationModeDescriptor && unbox_value<Input::ManipulationModes>(next) != Input::ManipulationModes::None)
            throw hresult_invalid_argument(L"WebView2.ManipulationMode must be None.");
        if (&key == &SourceDescriptor && next && closed) throw hresult_error(RO_E_CLOSED, closedMessage);
        FrameworkElement::replacing(key, previous, next);
    }

    void WebView2::replaced(Property const& key, Object const& previous, Object const& next)
    {
        FrameworkElement::replaced(key, previous, next);
        if (&key == &SourceDescriptor)
        {
            auto uri = next.try_as<Uri>();
            if (!uri) pendingUri = nullptr;
            else if (uri.RawUri() != updatingUri)
            {
                if (m_coreWebView && !creating) navigate_source(uri);
                else
                {
                    pendingUri = uri;
                    if (!creating) EnsureCoreWebView2Async();
                }
            }
        }
        else if (&key == &DefaultBackgroundColorDescriptor && controller)
        {
            while_open([&] { controller.DefaultBackgroundColor(DefaultBackgroundColor()); });
            update_background();
        }
        else if (&key == &VisibilityDescriptor) synchronize();
    }

    WebView2::Action WebView2::EnsureCoreWebView2Async()
    {
        return EnsureCoreWebView2Async(nullptr, nullptr);
    }

    WebView2::Action WebView2::EnsureCoreWebView2Async(Environment environment)
    {
        return EnsureCoreWebView2Async(environment, nullptr);
    }

    WebView2::Action WebView2::EnsureCoreWebView2Async(Environment environment, Options controllerOptions)
    {
        tracking.check_thread();
        auto lifetime = get_strong();
        if (closed) throw hresult_error(RO_E_CLOSED, closedMessage);
        if (auto active = creating; active && !m_coreWebView)
        {
            apartment_context ui;
            co_await resume_on_signal(active->done.get());
            co_await ui;
            if (closed) throw hresult_error(RO_E_CLOSED, closedMessage);
            if (!m_coreWebView) co_return;
        }
        if (m_coreWebView)
        {
            if (environment || controllerOptions)
            {
                if (m_coreWebViewEnvironment != environment)
                    throw hresult_invalid_argument(L"WebView2 was already initialized with a different CoreWebView2Environment.");
                if (options != controllerOptions)
                    throw hresult_invalid_argument(L"WebView2 was already initialized with different CoreWebView2ControllerOptions.");
            }
            co_return;
        }

        creating = std::make_shared<Creation>();
        struct Finish
        {
            std::shared_ptr<Creation>& current;
            ~Finish() { auto finished = std::exchange(current, {}); SetEvent(finished->done.get()); }
        } finish{ creating };

        hresult result{};
        try
        {
            warning(false);
            if (!environment && recovering) environment = m_coreWebViewEnvironment;
            if (!environment)
            {
                web::CoreWebView2EnvironmentOptions settings;
                auto languages = winrt::Windows::Globalization::ApplicationLanguages::Languages();
                if (languages.Size()) settings.Language(languages.GetAt(0));
                environment = co_await Environment::CreateWithOptionsAsync(L"", L"", settings);
            }
            if (closed) throw hresult_error(RO_E_CLOSED, closedMessage);
            parentWindow = parent_window();
            auto window = web::CoreWebView2ControllerWindowReference::CreateFromWindowHandle(reinterpret_cast<uint64_t>(parentWindow));
            auto create = controllerOptions ? environment.CreateCoreWebView2CompositionControllerAsync(window, controllerOptions)
                                            : environment.CreateCoreWebView2CompositionControllerAsync(window);
            auto composition = co_await create;
            auto browser = composition.as<web::CoreWebView2Controller>();
            if (closed)
            {
                browser.Close();
                throw hresult_error(RO_E_CLOSED, closedMessage);
            }
            m_coreWebViewEnvironment = environment;
            options = controllerOptions;
            controller = browser;
            m_coreWebViewCompositionController = composition;
            controller.IsVisible(false);
            controller.DefaultBackgroundColor(DefaultBackgroundColor());
            controller.ShouldDetectMonitorScaleChanges(false);
            m_coreWebView = controller.CoreWebView2();
            subscribe();
            recovering = false;
        }
        catch (...)
        {
            result = to_hresult();
            if (closed) throw;
            reset_controller(false);
        }

        fire<Controls::CoreWebView2InitializedEventArgs>(L"Microsoft.UI.Xaml.Controls.WebView2.CoreWebView2Initialized",
            make<CoreWebView2InitializedEventArgs>(result));
        if (closed) co_return;
        if (!m_coreWebView) pendingUri = nullptr;
        if (result == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)) warning(true);
        if (m_coreWebView)
        {
            attach();
            if (auto uri = std::exchange(pendingUri, nullptr); uri && m_coreWebView) navigate_source(uri);
        }
    }

    void WebView2::subscribe()
    {
        auto weak = get_weak();
        auto events = std::make_shared<Subscriptions>();
        events->starting = m_coreWebView.NavigationStarting(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get())
            {
                view->update_source();
                view->fire(L"Microsoft.UI.Xaml.Controls.WebView2.NavigationStarting", args);
            }
        });
        events->source = m_coreWebView.SourceChanged(auto_revoke, [weak](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->update_source();
        });
        events->completed = m_coreWebView.NavigationCompleted(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get())
            {
                view->update_source();
                view->fire(L"Microsoft.UI.Xaml.Controls.WebView2.NavigationCompleted", args);
            }
        });
        events->message = m_coreWebView.WebMessageReceived(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get()) view->fire(L"Microsoft.UI.Xaml.Controls.WebView2.WebMessageReceived", args);
        });
        events->failure = m_coreWebView.ProcessFailed(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get())
            {
                if (auto owner = view->host(); owner && owner->focused.get() == view->self()) owner->navigate(false);
                if (args.ProcessFailedKind() == web::CoreWebView2ProcessFailedKind::BrowserProcessExited)
                {
                    view->recovering = true;
                    view->reset_controller(false);
                }
                view->fire(L"Microsoft.UI.Xaml.Controls.WebView2.CoreProcessFailed", args);
            }
        });
        events->focus = controller.MoveFocusRequested(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto view = weak.get())
            {
                args.Handled(true);
                auto reason = args.Reason();
                if (reason != FocusReason::Next && reason != FocusReason::Previous) return;
                auto owner = view->host();
                if (!owner || owner->focused.get() != view->self()) return;
                if (!owner->navigate(reason == FocusReason::Previous) || owner->focused.get() == view->self())
                {
                    view->focusReason = reason;
                    view->pendingFocus = true;
                    view->move_focus();
                }
            }
        });
        events->cursor = m_coreWebViewCompositionController.CursorChanged(auto_revoke, [weak](auto const& sender, auto const&)
        {
            if (auto view = weak.get())
            {
                using Cursor = winrt::Windows::UI::Core::CoreCursorType;
                using Shape = UI::Input::InputSystemCursorShape;
                auto cursor = sender.Cursor();
                // InputSystemCursorShape preserves the CoreCursorType values except Custom.
                auto shape = cursor && cursor.Type() != Cursor::Custom ? static_cast<Shape>(cursor.Type()) : Shape::Arrow;
                view->ProtectedCursor(UI::Input::InputSystemCursor::Create(shape));
            }
        });
        subscriptions = events;
        register_drag();
    }

    void WebView2::update_source()
    {
        if (!m_coreWebView) return;
        while_open([&]
        {
            auto address = m_coreWebView.Source();
            if (!address.empty())
            {
                // Do not turn the reflected Source change into a second navigation.
                struct Reset { hstring& value; ~Reset() { value.clear(); } } reset{ updatingUri };
                updatingUri = address;
                Source(Uri(address));
            }
            update_history();
        });
    }

    void WebView2::update_history()
    {
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ writingHistory };
        writingHistory = true;
        CanGoBack(m_coreWebView && m_coreWebView.CanGoBack());
        CanGoForward(m_coreWebView && m_coreWebView.CanGoForward());
    }

    void WebView2::navigate_source(Uri const& uri)
    {
        while_open([&] { m_coreWebView.Navigate(uri.AbsoluteUri()); });
    }

    WebView2::Script WebView2::ExecuteScriptAsync(hstring javascriptCode)
    {
        auto lifetime = get_strong();
        auto core = CoreWebView2();
        if (!core) throw hresult_illegal_method_call(hstring(L"ExecuteScriptAsync(): ") + missingMessage);
        try { co_return co_await core.ExecuteScriptAsync(javascriptCode); }
        catch (hresult_error const& error)
        {
            if (error.code() != HRESULT_FROM_WIN32(ERROR_INVALID_STATE)) throw;
        }
        co_return hstring{};
    }

    void WebView2::Reload()
    {
        if (!CoreWebView2()) throw hresult_illegal_method_call(hstring(L"Reload(): ") + missingMessage);
        while_open([&] { m_coreWebView.Reload(); });
    }

    void WebView2::NavigateToString(hstring const& html)
    {
        if (!CoreWebView2()) throw hresult_illegal_method_call(hstring(L"NavigateToString(): ") + missingMessage);
        while_open([&] { m_coreWebView.NavigateToString(html); });
    }

    void WebView2::GoBack()
    {
        if (CoreWebView2() && CanGoBack()) while_open([&] { m_coreWebView.GoBack(); });
    }

    void WebView2::GoForward()
    {
        if (CoreWebView2() && CanGoForward()) while_open([&] { m_coreWebView.GoForward(); });
    }

    void WebView2::class_GotFocus(Xaml::RoutedEventArgs const&)
    {
        pendingFocus = true;
        move_focus();
    }

    void WebView2::class_LostFocus(Xaml::RoutedEventArgs const&)
    {
        pendingFocus = false;
    }

    void WebView2::move_focus()
    {
        if (!controller || !pendingFocus) return;
        while_open([&]
        {
            if (!controller.IsVisible()) return;
            pendingFocus = false;
            try { controller.MoveFocus(focusReason); }
            catch (hresult_invalid_argument const&) {}
        });
    }

    void WebView2::reset_controller(bool final)
    {
        subscriptions.reset();
        revoke_drag();
        detach(final);
        m_coreWebView = nullptr;
        m_coreWebViewCompositionController = nullptr;
        if (auto old = std::exchange(controller, nullptr))
            while_open([&] { old.Close(); });
        if (temporary) DestroyWindow(std::exchange(temporary, nullptr));
        parentWindow = nullptr;
        ResetMouseInputState();
        m_hasTouchCapture.clear();
        m_hasMouseCapture = m_hasPenCapture = m_isMouseLeaveNeeded = false;
        if (!final)
        {
            ReleasePointerCaptures();
            ProtectedCursor(nullptr);
            update_history();
        }
    }

    void WebView2::shutdown(bool final)
    {
        if (std::exchange(closed, true)) return;
        pendingUri = nullptr;
        reset_controller(final);
        options = nullptr;
        m_coreWebViewEnvironment = nullptr;
        if (!final) warning(false);
    }

    void WebView2::Close()
    {
        tracking.check_thread();
        shutdown(false);
    }

    WebView2::Visuals WebView2::children()
    {
        if (auto message = missingRuntime.get()) return { message };
        return {};
    }

    void WebView2::warning(bool show)
    {
        if (auto old = missingRuntime.get())
        {
            orphan(old);
            missingRuntime.set(nullptr);
            InvalidateMeasure();
        }
        if (!show) return;
        Controls::TextBlock text;
        text.Text(bar_resource(L"WarningSuitableWebView2NotFound",
            L"A suitable version of Microsoft Edge WebView2 Runtime was not detected. "));
        text.Inlines().Append(Documents::LineBreak());
        Documents::Run label;
        label.Text(bar_resource(L"DownloadWebView2Runtime", L"Download and install WebView2 Runtime"));
        Documents::Hyperlink link;
        link.Inlines().Append(label);
        link.NavigateUri(Uri(L"https://aka.ms/winui3/webview2download/"));
        text.Inlines().Append(link);
        missingRuntime.set(text);
        adopt(text);
        InvalidateMeasure();
    }

    WebView2::Color WebView2::DefaultDefaultBackgroundColor() { return { 255, 255, 255, 255 }; }

    web::CoreWebView2 WebView2::CoreWebView2() { tracking.check_thread(); return m_coreWebView; }
}
#endif
