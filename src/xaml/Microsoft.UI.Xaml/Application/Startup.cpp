// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/ResourceManagerRequestedEventArgs/ResourceManagerRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/UnhandledExceptionEventArgs/UnhandledExceptionEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/DebugSettings/DebugSettings.h"
#include "xaml/Microsoft.UI.Xaml/Application/Application.h"
#include "xaml/Microsoft.UI.Xaml/ApplicationInitializationCallbackParams/ApplicationInitializationCallbackParams.h"
#include "xaml/Microsoft.UI.Xaml.Media/FontFamily/FontFamily.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkViewSource/FrameworkViewSource.h"
#include "xaml/Microsoft.UI.Xaml/LaunchActivatedEventArgs/LaunchActivatedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/ResourceDictionary/ResourceDictionary.h"
#include "xaml/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.h"

#include <appmodel.h>
#include <winrt/Windows.ApplicationModel.Background.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Globalization.Fonts.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
#define WINUI_XAML_STARTUP
#include "xaml/Microsoft.UI.Xaml.Media/FontFamily/FontFamily.cpp"
#undef WINUI_XAML_STARTUP
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace
    {
        using Queue = UI::Dispatching::DispatcherQueue;
        using Controller = UI::Dispatching::DispatcherQueueController;
        using CoreApp = winrt::Windows::ApplicationModel::Core::CoreApplication;
        using UISettings = winrt::Windows::UI::ViewManagement::UISettings;
        using UIColorType = winrt::Windows::UI::ViewManagement::UIColorType;

        struct CoreEvents
        {
            CoreApp::BackgroundActivated_revoker background;
            CoreApp::Suspending_revoker suspending;
            CoreApp::Resuming_revoker resuming;
            CoreApp::EnteredBackground_revoker entered;
            CoreApp::LeavingBackground_revoker leaving;
            explicit CoreEvents(Queue const&);
        };

        struct AccentColors
        {
            UISettings settings{ nullptr };
            event_token token{};

            ~AccentColors()
            {
                if (settings && token.value) settings.ColorValuesChanged(token);
            }

            void update(Xaml::ResourceDictionary const& dictionary)
            {
                static constexpr std::pair<std::wstring_view, UIColorType> colors[]{
                    { L"SystemAccentColor", UIColorType::Accent },
                    { L"SystemAccentColorLight1", UIColorType::AccentLight1 },
                    { L"SystemAccentColorLight2", UIColorType::AccentLight2 },
                    { L"SystemAccentColorLight3", UIColorType::AccentLight3 },
                    { L"SystemAccentColorDark1", UIColorType::AccentDark1 },
                    { L"SystemAccentColorDark2", UIColorType::AccentDark2 },
                    { L"SystemAccentColorDark3", UIColorType::AccentDark3 },
                };
                auto implementation = get_self<ResourceDictionary>(dictionary);
                for (auto const& [key, type] : colors)
                {
                    winrt::Windows::UI::Color color{ 255, 255, 0, 255 };
                    if (settings)
                    {
                        try { color = settings.GetColorValue(type); }
                        catch (hresult_error const&) { /* Use the legacy fallback on platforms without accent colors. */ }
                    }
                    implementation->store_item(ResourceDictionary::Key::from(box_value(hstring(key))), box_value(color));
                }
                implementation->refresh();
            }
        };

        // The last UI thread releases the process application. A worker can
        // observe Current without joining a UI thread's dispatcher lifetime.
        std::mutex applicationMutex;
        std::weak_ptr<Xaml::Application> application;
        weak_ref<Xaml::Application> previousApplication;

        std::shared_ptr<Xaml::Application> register_application(Xaml::Application const& app, bool island)
        {
            auto candidate = std::make_shared<Xaml::Application>(app);
            auto weak = make_weak(app);
            std::shared_ptr<Xaml::Application> existing;
            {
                std::scoped_lock lock(applicationMutex);
                existing = application.lock();
                if (!existing)
                {
                    application = candidate;
                    previousApplication = std::move(weak);
                    return candidate;
                }
            }
            // Concurrent island initializers share the winner. A second
            // explicit Application instance would break process identity.
            if (!island && *existing != app) throw hresult_illegal_method_call();
            return existing;
        }

        struct ApplicationThread
        {
            std::shared_ptr<Xaml::Application> current;
            Xaml::ResourceDictionary resources{ nullptr };
            Xaml::ResourceDictionary system{ nullptr };
            std::map<hstring, Xaml::ResourceDictionary> defaultStyles;
            std::unique_ptr<AccentColors> accent;
            ResourceManagerRequestedEventArgs::Manager manager{ nullptr };
            bool requestingManager{};
            bool attemptedSystemLoad{};
            bool starting{}, running{}, exiting{}, universal{};
            bool inLoop{}, closingWindows{};
            Xaml::DispatcherShutdownMode mode{ Xaml::DispatcherShutdownMode::OnExplicitShutdown };
            std::unique_ptr<CoreEvents> events;
        };
        thread_local ApplicationThread state;

        void exit_desktop_loop()
        {
            if (state.exiting) return;
            // A host using WindowsXamlManager can supply its own Win32 pump.
            if (!state.starting && !state.running)
            {
                PostQuitMessage(0);
                return;
            }
            // During initialization and OnLaunched, Start can simply skip the loop.
            if (state.inLoop) Queue::GetForCurrentThread().EnqueueEventLoopExit();
            state.exiting = true;
        }

        template<class T> struct Deferral
        {
            explicit Deferral(T const& value) : operation(value) {}
            ~Deferral()
            {
                try { operation.Complete(); } catch (hresult_error const&) {}
            }
            T operation;
        };

        // Keep the OS operation open until its notification reaches the main
        // view, including when the queue discards pending work during teardown.
        template<class GetDeferral, class Notify>
        auto lifecycle(Queue const& queue, GetDeferral defer, Notify notify)
        {
            return [queue, defer, notify](auto const&, auto const& args)
            {
                if (queue.HasThreadAccess())
                {
                    if (auto app = state.current) notify(*app, args);
                    return;
                }
                auto pending = defer(args);
                queue.TryEnqueue([pending, value = agile_ref(args), notify]
                {
                    if (auto app = state.current) notify(*app, value.get());
                });
            };
        }

        CoreEvents::CoreEvents(Queue const& queue)
        {
            auto hold = [](auto const& operation)
            {
                auto token = operation.GetDeferral();
                return std::make_shared<Deferral<decltype(token)>>(token);
            };
            background = CoreApp::BackgroundActivated(auto_revoke, lifecycle(queue,
                [hold](auto const& args) { return hold(args.TaskInstance()); },
                [](Xaml::Application const& app, auto const& args)
                {
                    app.as<Xaml::IApplicationOverridesFeature_UwpSupportApi>().OnBackgroundActivated(args);
                }));
            suspending = CoreApp::Suspending(auto_revoke, lifecycle(queue,
                [hold](auto const& args) { return hold(args.SuspendingOperation()); },
                [](auto const& app, auto const& args) { get_self<Application>(app)->m_Suspending(app, args); }));
            resuming = CoreApp::Resuming(auto_revoke, lifecycle(queue,
                [](auto const&) { return nullptr; },
                [](auto const& app, auto const& args) { get_self<Application>(app)->m_Resuming(app, args); }));
            entered = CoreApp::EnteredBackground(auto_revoke, lifecycle(queue, hold,
                [](auto const& app, auto const& args) { get_self<Application>(app)->m_EnteredBackground(app, args); }));
            leaving = CoreApp::LeavingBackground(auto_revoke, lifecycle(queue, hold,
                [](auto const& app, auto const& args) { get_self<Application>(app)->m_LeavingBackground(app, args); }));
        }
    }

#define WINUI_XAML_STARTUP_1
#include "xaml/Microsoft.UI.Xaml/Application/Application.cpp"
#undef WINUI_XAML_STARTUP_1

#define WINUI_XAML_STARTUP
#include "xaml/Microsoft.UI.Xaml/ResourceManagerRequestedEventArgs/ResourceManagerRequestedEventArgs.cpp"
#undef WINUI_XAML_STARTUP

#define WINUI_XAML_STARTUP_2
#include "xaml/Microsoft.UI.Xaml/Application/Application.cpp"
#undef WINUI_XAML_STARTUP_2
}
