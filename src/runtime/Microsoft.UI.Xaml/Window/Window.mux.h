// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Window.g.h"
#include "runtime/Microsoft.UI.Xaml/WindowChrome/WindowChrome.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlIsland/BackdropTarget.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/XamlIslandRoot/XamlIslandRoot.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct __declspec(uuid("EECDBF0E-BAE9-4CB6-A68E-9598E1CB57BB")) IWindowNative : ::IUnknown
    {
        virtual HRESULT __stdcall get_WindowHandle(HWND*) noexcept = 0;
    };

    struct Window : mux::runtime::Tracked<Window, WindowT<Window, IWindowNative, BackdropTarget,
        ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Core = winrt::Windows::UI::Core::CoreWindow;
        using Size = winrt::Windows::Foundation::Size;
        using Rect = winrt::Windows::Foundation::Rect;
        using Queue = UI::Dispatching::DispatcherQueue;
        using NativeWindow = UI::Windowing::AppWindow;
        using Presenter = UI::Windowing::OverlappedPresenter;
        using Visual = Xaml::UIElement;
        using Root = Hosting::implementation::XamlIslandRoot;

        Window();
        explicit Window(Core const&);
        ~Window();
        static Xaml::Window Current();
        Rect Bounds();
        bool Visible();
        Visual Content();
        void Content(Visual const&);
        Core CoreWindow() { tracking.check_thread(); return core; }
        UI::Composition::Compositor Compositor();
        winrt::Windows::UI::Core::CoreDispatcher Dispatcher();
        Queue DispatcherQueue() { tracking.check_thread(); return queue; }
        hstring Title();
        void Title(hstring const&);
        bool ExtendsContentIntoTitleBar();
        void ExtendsContentIntoTitleBar(bool);
        void Activate();
        void Close();
        void SetTitleBar(Visual const&);
        BackdropValue SystemBackdrop();
        void SystemBackdrop(Media::SystemBackdrop const&);
        void SystemBackdrop(SystemBrush const&);
        NativeWindow AppWindow();
        HRESULT __stdcall get_WindowHandle(HWND*) noexcept override;
        double Width();
        void Width(double);
        double Height();
        void Height(double);
        double MinWidth() { return limit(MinX); }
        void MinWidth(double value) { limit(MinX, value); }
        double MinHeight() { return limit(MinY); }
        void MinHeight(double value) { limit(MinY, value); }
        double MaxWidth() { return limit(MaxX); }
        void MaxWidth(double value) { limit(MaxX, value); }
        double MaxHeight() { return limit(MaxY); }
        void MaxHeight(double value) { limit(MaxY, value); }
        hstring PlacementId() { tracking.check_thread(); return placement; }
        void PlacementId(hstring const&);

        template<typename Args>
        using Handler = winrt::Windows::Foundation::TypedEventHandler<mux::runtime::Object, Args>;
        event_token Activated(Handler<Xaml::WindowActivatedEventArgs> const& value) { return activated.add(tracking, value); }
        void Activated(event_token const& token) noexcept { activated.remove(token); }
        event_token Closed(Handler<Xaml::WindowEventArgs> const& value) { return closedEvent.add(tracking, value); }
        void Closed(event_token const& token) noexcept { closedEvent.remove(token); }
        event_token SizeChanged(Handler<Xaml::WindowSizeChangedEventArgs> const& value) { return resized.add(tracking, value); }
        void SizeChanged(event_token const& token) noexcept { resized.remove(token); }
        event_token VisibilityChanged(Handler<Xaml::WindowVisibilityChangedEventArgs> const& value) { return visibility.add(tracking, value); }
        void VisibilityChanged(event_token const& token) noexcept { visibility.remove(token); }

        void attach_view();
        void shutdown() noexcept;

    private:
        template<typename Args> struct Subscription
        {
            event_token add(mux::runtime::Lifetime& owner, Handler<Args> const& value)
            {
                owner.check_thread();
                if (!value) throw hresult_invalid_argument();
                auto entry = std::make_unique<mux::runtime::tracker_ref<Handler<Args>>>(owner);
                entry->set(value);
                handlers.emplace(++serial, std::move(entry));
                return event_token{ serial };
            }
            void remove(event_token token) noexcept { handlers.erase(token.value); }
            void raise(Window& window, Args const& args)
            {
                auto sender = window.get_strong().as<Xaml::Window>();
                auto high = serial;
                int64_t last{};
                for (;;)
                {
                    auto pos = handlers.upper_bound(last);
                    if (pos == handlers.end() || pos->first > high) break;
                    last = pos->first;
                    pos->second->get()(sender, args);
                }
            }
            int64_t serial{};
            std::map<int64_t, std::unique_ptr<mux::runtime::tracker_ref<Handler<Args>>>> handlers;
        };

        void check_open();
        void initialize();
        void release_resources() noexcept;
        bool request_close(bool forced);
        void on_activation(WindowActivationState);
        void on_size(Size);
        void on_visibility(bool);
        static LRESULT CALLBACK procedure(HWND, UINT, WPARAM, LPARAM) noexcept;
        LRESULT message(HWND, UINT, WPARAM, LPARAM);
        void resize_bridge();
        double scale() const;
        bool overlapped() const;
        void remember_size();
        Size restored_size();
        SIZE frame_pixels();
        void apply_size();
        enum Dimension { MinX, MinY, MaxX, MaxY, All };
        double limit(Dimension);
        void limit(Dimension, double);
        void apply_limits(Dimension which = All, bool clear = false);
        bool restore_placement() noexcept;
        void save_placement() noexcept;

        HWND handle{}, lastFocus{};
        Queue queue{ nullptr };
        Core core{ nullptr };
        UI::Content::CoreWindowSiteBridge coreBridge{ nullptr };
        NativeWindow appWindow{ nullptr };
        com_ptr<Root> root;
        com_ptr<WindowChrome> chrome;
        BackdropConnection backdrop{ tracking };
        event_token changed{}, takeFocus{};
        Queue::ShutdownStarting_revoker stopping;
        Core::Activated_revoker coreActivated;
        Core::SizeChanged_revoker coreResized;
        Core::VisibilityChanged_revoker coreVisibility;
        Core::Closed_revoker coreClosed;
        Subscription<Xaml::WindowActivatedEventArgs> activated;
        Subscription<Xaml::WindowEventArgs> closedEvent;
        Subscription<Xaml::WindowSizeChangedEventArgs> resized;
        Subscription<Xaml::WindowVisibilityChangedEventArgs> visibility;
        std::unique_ptr<weak_ref<Window>> messageTarget;
        Size lastBounds{}, reported{}, restored{}, frameDips{};
        std::optional<double> pendingWidth, pendingHeight;
        std::optional<double> limits[4];
        hstring placement;
        bool closing{}, closed{}, visible{}, shown{}, activating{}, savePlacement{}, applyingPlacement{};
        bool explicitHeight{}, sizing{}, trackPending{}, destroying{}, queueStopping{};
    };
}
