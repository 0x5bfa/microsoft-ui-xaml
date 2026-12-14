// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Media::implementation { struct FrameClock; }
namespace winrt::Microsoft::UI::Xaml::Input::implementation { struct FocusEvents; struct KeyTips; }

#include "Hosting.WindowsXamlManager.g.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    struct WindowsXamlManager : WindowsXamlManagerT<WindowsXamlManager>
    {
        using Manager = Hosting::WindowsXamlManager;
        using Args = Hosting::XamlShutdownCompletedOnThreadEventArgs;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Manager, Args>;
        using Queue = UI::Dispatching::DispatcherQueue;
        using Shutdown = UI::Dispatching::DispatcherQueueShutdownStartingEventArgs;

        static Manager InitializeForCurrentThread();
        static Manager GetForCurrentThread();
        static WindowsXamlManager& current();
        event_token XamlShutdownCompletedOnThread(Handler const& value) { return completed.add(value); }
        void XamlShutdownCompletedOnThread(event_token const& token) noexcept { completed.remove(token); }
        // The dispatcher owns the apartment lifetime, including the interval between islands.
        void Close() { if (!shuttingDown) verify(); }
        void verify();
        void shutdown(Shutdown const&);
        UI::Composition::Compositor compositor{ nullptr };
        Queue queue{ nullptr };
        std::shared_ptr<Xaml::Media::implementation::FrameClock> frames;
        std::shared_ptr<Xaml::Input::implementation::FocusEvents> focusEvents;
        std::shared_ptr<Xaml::Input::implementation::KeyTips> keyTips;
        Xaml::Media::Animation::ConnectedAnimationService animations{ nullptr };
        std::vector<weak_ref<Hosting::DesktopWindowXamlSource>> roots;
        // Track all desktop HWNDs, retaining the composed Window only after Activate.
        struct DesktopWindow
        {
            weak_ref<Xaml::Window> reference;
            Xaml::Window active{ nullptr };
        };
        std::map<HWND, DesktopWindow> windows;
        event<Handler> completed;
        event_token subscription{};
        Xaml::DxamlCoreTestHooks testHooks{ nullptr };
        Xaml::Input::LastInputDeviceType lastInput{};
        bool shuttingDown{};
    };
}
