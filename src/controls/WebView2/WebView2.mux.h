// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.WebView2.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace web = winrt::Microsoft::Web::WebView2::Core;

    struct __declspec(uuid("2EE738F4-402C-4F6E-9F93-DEDD89F09B49")) IHwndComponentHost : ::IUnknown
    {
        virtual HWND STDMETHODCALLTYPE GetComponentHwnd() noexcept = 0;
    };

    struct WebView2 : generated::WebView2T<WebView2, IHwndComponentHost>
    {
        using Action = winrt::Windows::Foundation::IAsyncAction;
        using Script = winrt::Windows::Foundation::IAsyncOperation<hstring>;
        using Uri = winrt::Windows::Foundation::Uri;
        using Color = winrt::Windows::UI::Color;
        using Environment = web::CoreWebView2Environment;
        using Options = web::CoreWebView2ControllerOptions;
        using FocusReason = web::CoreWebView2MoveFocusReason;
        using Point = winrt::Windows::Foundation::Point;
        using PointerArgs = Input::PointerRoutedEventArgs;
        using PointerPoint = UI::Input::PointerPoint;
        using DragArgs = Xaml::DragEventArgs;

        WebView2();
        ~WebView2();
        static Color DefaultDefaultBackgroundColor() { return { 255, 255, 255, 255 }; }
        web::CoreWebView2 CoreWebView2() { tracking.check_thread(); return m_coreWebView; }
        Action EnsureCoreWebView2Async();
        Action EnsureCoreWebView2Async(Environment environment);
        Action EnsureCoreWebView2Async(Environment environment, Options controllerOptions);
        Script ExecuteScriptAsync(hstring javascriptCode);
        void Reload();
        void GoForward();
        void GoBack();
        void NavigateToString(hstring const&);
        void Close();

        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Visuals children() override;
        Peer OnCreateAutomationPeer() override;
        HWND STDMETHODCALLTYPE GetComponentHwnd() noexcept override;
        com_ptr<::IUnknown> provider(HWND window = nullptr);

        void class_GotFocus(Xaml::RoutedEventArgs const&) override;
        void class_LostFocus(Xaml::RoutedEventArgs const&) override;
        void class_PointerPressed(PointerArgs const&) override;
        void class_PointerReleased(PointerArgs const&) override;
        void class_PointerMoved(PointerArgs const&) override;
        void class_PointerEntered(PointerArgs const&) override;
        void class_PointerExited(PointerArgs const&) override;
        void class_PointerWheelChanged(PointerArgs const&) override;
        void class_PointerCanceled(PointerArgs const&) override;
        void class_PointerCaptureLost(PointerArgs const&) override;
        void class_DragEnter(DragArgs const&) override;
        void class_DragLeave(DragArgs const&) override;
        void class_DragOver(DragArgs const&) override;
        void class_Drop(DragArgs const&) override;

    private:
        template<class Args> void fire(std::wstring_view eventName, Args const& args)
        {
            using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::WebView2, Args>;
            raise<Handler>(eventName, get_strong().as<Controls::WebView2>(), args);
        }
        template<class F> static void while_open(F&& call)
        {
            // The browser may process WM_CLOSE on its input window before XAML.
            try { call(); }
            catch (hresult_error const& e)
            {
                if (e.code() != HRESULT_FROM_WIN32(ERROR_INVALID_STATE)) throw;
            }
        }
        void subscribe();
        void shutdown(bool final);
        void reset_controller(bool final);
        void update_source();
        void update_history();
        void navigate_source(Uri const&);
        void move_focus();
        void warning(bool show);

        HWND parent_window();
        void attach();
        void detach(bool final);
        void synchronize();
        void update_background();

        void OnXamlPointerMessage(UINT message, PointerArgs const&);
        void FillPointerPenInfo(PointerPoint const&, web::CoreWebView2PointerInfo);
        void FillPointerTouchInfo(PointerPoint const&, web::CoreWebView2PointerInfo);
        void FillPointerInfo(PointerPoint const&, web::CoreWebView2PointerInfo, PointerArgs const&);
        uint32_t GetPointerFlags(PointerPoint const&);
        Rect ScaleRectToPhysicalPixels(Rect);
        Point ScalePointToPhysicalPixels(Point);
        void ResetPointerHelper(PointerArgs const&);
        void ResetMouseInputState();
        void SendMouseLeave();
        void register_drag();
        void revoke_drag() noexcept;
        enum class Drag { Enter, Over, Drop };
        void route_drag(DragArgs const&, Drag);

        struct Creation;
        struct Subscriptions;
        struct Placement;
        std::shared_ptr<Creation> creating;
        std::shared_ptr<Subscriptions> subscriptions;
        std::shared_ptr<Placement> placement;
        mux::runtime::tracker_ref<Visual> missingRuntime{ tracking };
        Environment m_coreWebViewEnvironment{ nullptr };
        Options options{ nullptr };
        web::CoreWebView2Controller controller{ nullptr };
        web::CoreWebView2CompositionController m_coreWebViewCompositionController{ nullptr };
        web::CoreWebView2 m_coreWebView{ nullptr };
        Uri pendingUri{ nullptr };
        hstring updatingUri;
        HWND temporary{}, parentWindow{};
        bool closed{}, writingHistory{}, recovering{}, pendingFocus{};
        FocusReason focusReason{};
        float m_rasterizationScale{ 1 };
        bool m_isLeftMouseButtonPressed{}, m_isMiddleMouseButtonPressed{}, m_isRightMouseButtonPressed{};
        bool m_isXButton1Pressed{}, m_isXButton2Pressed{}, m_isMouseLeaveNeeded{};
        bool m_hasMouseCapture{}, m_hasPenCapture{};
        std::map<int32_t, bool> m_hasTouchCapture;
        PointerPoint m_lastPointerPoint{ nullptr };
        event_token dragToken{};
    };
}
