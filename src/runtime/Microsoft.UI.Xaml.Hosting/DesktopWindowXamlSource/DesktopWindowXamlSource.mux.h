// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Hosting.DesktopWindowXamlSource.g.h"
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    struct DesktopWindowXamlSource : DesktopWindowXamlSourceT<DesktopWindowXamlSource>
    {
        using Source = Hosting::DesktopWindowXamlSource;
        using Request = Hosting::XamlSourceFocusNavigationRequest;
        using GotFocusHandler = winrt::Windows::Foundation::TypedEventHandler<Source, Hosting::DesktopWindowXamlSourceGotFocusEventArgs>;
        using TakeFocusHandler = winrt::Windows::Foundation::TypedEventHandler<Source, Hosting::DesktopWindowXamlSourceTakeFocusRequestedEventArgs>;
        using Bridge = UI::Content::DesktopChildSiteBridge;
        using Island = UI::Content::ContentIsland;
        using Backdrop = Xaml::Media::SystemBackdrop;
        using Visual = Xaml::UIElement;

        ~DesktopWindowXamlSource();
        void Initialize(UI::WindowId const&);
        void Close();
        void check_open();
        void present();
        void schedule();
        void synchronize();
        void attach_island();
        void connect_navigation();
        void disconnect_input() noexcept;
        void disconnect_site() noexcept;
        void reconnect();
        void bind_bridge(Bridge const&, Island const&, mux::runtime::Container const&, HWND);
        void detach_bridge() noexcept;
        Bridge SiteBridge() { if (thread != GetCurrentThreadId()) throw hresult_wrong_thread(); return bridge; }
        Visual Content() { check_open(); return content; }
        void Content(Visual const&);
        bool HasFocus();
        Backdrop SystemBackdrop() { check_open(); return backdrop; }
        void SystemBackdrop(Backdrop const& value)
        {
            check_open();
            if (backdrop == value) return;
            backdrop = value;
            synchronize();
        }
        bool ShouldConstrainPopupsToWorkArea() { return constrain; }
        void ShouldConstrainPopupsToWorkArea(bool value)
        {
            check_open();
            if (std::exchange(constrain, value) != value && host) host->invalidate();
        }
        Hosting::XamlSourceFocusNavigationResult NavigateFocus(Request const&);
        event_token TakeFocusRequested(TakeFocusHandler const& value) { return takeFocus.add(value); }
        void TakeFocusRequested(event_token const& token) noexcept { takeFocus.remove(token); }
        event_token GotFocus(GotFocusHandler const& value) { return gotFocus.add(value); }
        void GotFocus(event_token const& token) noexcept { gotFocus.remove(token); }

        event<GotFocusHandler> gotFocus;
        event<TakeFocusHandler> takeFocus;
        std::function<void()> onBridgeClosed, onIslandReplaced;
        Visual content{ nullptr };
        Backdrop backdrop{ nullptr };
        Bridge bridge{ nullptr };
        Island island{ nullptr };
        std::shared_ptr<mux::runtime::Host> host;
        UI::Input::InputFocusController focus{ nullptr };
        UI::Input::InputKeyboardSource keyboard{ nullptr };
        event_token changed{}, connected{}, disconnected{}, bridgeClosed{}, islandClosed{}, navigation{};
        event_token gained{}, lost{}, down{}, up{}, systemDown{}, systemUp{}, character{};
        DWORD thread = GetCurrentThreadId();
        uint64_t generation{};
        bool constrain{ true }, closed{}, pending{}, attached{}, initializing{}, detaching{};
    };
}
