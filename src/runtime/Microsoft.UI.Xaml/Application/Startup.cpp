// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ResourceManagerRequestedEventArgs/ResourceManagerRequestedEventArgs.h"
#include "runtime/Microsoft.UI.Xaml/UnhandledExceptionEventArgs/UnhandledExceptionEventArgs.h"
#include "runtime/Microsoft.UI.Xaml/DebugSettings/DebugSettings.h"
#include "runtime/Microsoft.UI.Xaml/Application/Application.h"
#include "runtime/Microsoft.UI.Xaml/ApplicationInitializationCallbackParams/ApplicationInitializationCallbackParams.h"
#include "runtime/Microsoft.UI.Xaml.Media/FontFamily/FontFamily.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkViewSource/FrameworkViewSource.h"
#include "runtime/Microsoft.UI.Xaml/LaunchActivatedEventArgs/LaunchActivatedEventArgs.h"
#include "runtime/Microsoft.UI.Xaml/ResourceDictionary/ResourceDictionary.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.h"

#include <appmodel.h>
#include <winrt/Windows.ApplicationModel.Background.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Globalization.Fonts.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    hstring FontFamily::default_name()
    {
        using namespace winrt::Windows::Globalization;
        hstring language{ L"en-US" };
        try
        {
            auto languages = ApplicationLanguages::Languages();
            if (languages.Size()) language = languages.GetAt(0);
        }
        catch (hresult_error const&) { /* No application language context. */ }
        if (language == L"ja" || language == L"ja-JP" || language == L"ko" || language == L"ko-KR")
            return Fonts::LanguageFontGroup(language).UITextFont().FontFamily();

        wchar_t scripts[6]{};
        bool latin = GetLocaleInfoEx(language.c_str(), LOCALE_SSCRIPTS, scripts, ARRAYSIZE(scripts)) &&
            CompareStringOrdinal(scripts, -1, L"Latn;", -1, TRUE) == CSTR_EQUAL;
        return latin ? L"Segoe UI Variable" : L"Segoe UI";
    }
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

    Application::Application()
    {
        settings = make<implementation::DebugSettings>();
        using namespace winrt::Windows::UI::ViewManagement;
        auto background = UISettings().GetColorValue(UIColorType::Background);
        theme = background.R + background.G + background.B < 384 ?
            Xaml::ApplicationTheme::Dark : Xaml::ApplicationTheme::Light;
    }

    Application::App Application::Current()
    {
        if (state.current) return *state.current;
        std::shared_ptr<App> current;
        {
            std::scoped_lock lock(applicationMutex);
            current = application.lock();
        }
        return current ? *current : nullptr;
    }

    ResourceManagerRequestedEventArgs::Manager ResourceManagerRequestedEventArgs::request()
    {
        namespace mrt = winrt::Microsoft::Windows::ApplicationModel::Resources;
        if (state.manager) return state.manager;
        auto app = state.current;
        // A lookup in the event handler itself must not raise a second request.
        if (!app || state.requestingManager) return mrt::ResourceManager();
        state.requestingManager = true;
        struct Reset { ~Reset() { state.requestingManager = false; } } reset;
        auto args = make<ResourceManagerRequestedEventArgs>();
        get_self<Application>(*app)->m_ResourceManagerRequested(*app, args);
        auto manager = args.CustomResourceManager();
        if (!manager) manager = mrt::ResourceManager();
        if (app == state.current) state.manager = manager;
        return manager;
    }

    bool Application::unhandled(hresult code, hstring const& message)
    {
        auto app = Current();
        if (!app) return false;
        auto args = make<UnhandledExceptionEventArgs>(code, message);
        get_self<Application>(app)->m_UnhandledException(app, args);
        return args.Handled();
    }

    void Application::attach(App const& app)
    {
        if (state.current) throw hresult_illegal_method_call();
        state.current = register_application(app, false);
    }

    void Application::initialize_island()
    {
        if (state.starting || state.current) return;
        weak_ref<App> previous;
        {
            std::scoped_lock lock(applicationMutex);
            state.current = application.lock();
            if (state.current) return;
            previous = previousApplication;
        }
        auto app = previous.get();
        if (!app) app = make<Application>();
        state.current = register_application(app, true);
    }

    Hosting::WindowsXamlManager Application::initialize_view(ViewApplication& source, bool main)
    {
        if (state.current || state.starting) throw hresult_illegal_method_call();
        state.starting = state.universal = true;
        try
        {
            auto manager = Hosting::implementation::WindowsXamlManager::InitializeForCurrentThread();
            if (main)
            {
                agile_ref<Xaml::ApplicationInitializationCallback> initializer;
                {
                    std::scoped_lock lock(source.mutex);
                    initializer = std::exchange(source.callback, nullptr);
                }
                auto callback = initializer.get();
                if (!callback) throw hresult_illegal_method_call();
                callback(make<ApplicationInitializationCallbackParams>());
                if (!state.current) throw hresult_illegal_method_call();
                state.events = std::make_unique<CoreEvents>(Queue::GetForCurrentThread());
                agile_ref<App> current(*state.current);
                std::scoped_lock lock(source.mutex);
                source.current = std::move(current);
            }
            else
            {
                agile_ref<App> current;
                {
                    std::scoped_lock lock(source.mutex);
                    current = source.current;
                }
                auto app = current.get();
                if (!app) throw hresult_illegal_method_call();
                attach(app);
            }
            state.starting = false;
            state.running = true;
            return manager;
        }
        catch (...)
        {
            shutdown();
            throw;
        }
    }

    Xaml::ResourceDictionary Application::system_resources()
    {
        if (!state.current || state.attemptedSystemLoad) return state.system;
        state.attemptedSystemLoad = true;
        try
        {
            auto resources = make<ResourceDictionary>();
            auto accent = std::make_unique<AccentColors>();
            try { accent->settings = UISettings{}; }
            catch (hresult_error const&) { /* A standalone host may lack UISettings. */ }
            accent->update(resources);
            state.system = resources;

            auto themes = make<ResourceDictionary>();
            try
            {
                themes.Source(Uri(L"ms-appx:///System/ThemeResources.xaml"));
                resources.MergedDictionaries().Append(themes);
            }
            catch (hresult_error const& error)
            {
                if (error.code() != HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)) throw;
            }

            auto queue = Queue::GetForCurrentThread();
            if (accent->settings && queue)
                accent->token = accent->settings.ColorValuesChanged([queue, weak = make_weak(resources)](auto const&, auto const&)
                {
                    queue.TryEnqueue([weak]
                    {
                        if (auto dictionary = weak.get(); dictionary && dictionary == state.system && state.accent)
                            state.accent->update(dictionary);
                    });
                });
            state.accent = std::move(accent);
        }
        catch (...)
        {
            state.system = nullptr;
            state.attemptedSystemLoad = false;
            throw;
        }
        return state.system;
    }

    Xaml::ResourceDictionary Application::default_style_resources(Uri const& uri)
    {
        auto key = uri.AbsoluteUri();
        auto [entry, inserted] = state.defaultStyles.try_emplace(key, nullptr);
        if (!inserted) return entry->second;
        try
        {
            auto dictionary = make<ResourceDictionary>();
            dictionary.Source(uri);
            entry->second = dictionary;
        }
        catch (hresult_error const& error)
        {
            // A standalone host can run without the product theme payload.
            if (error.code() != HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
            {
                state.defaultStyles.erase(key);
                throw;
            }
        }
        catch (...)
        {
            state.defaultStyles.erase(key);
            throw;
        }
        return entry->second;
    }

    void Application::shutdown()
    {
        state.events.reset();
        state = {};
    }

    void Application::Start(Xaml::ApplicationInitializationCallback const& callback)
    {
        if (!callback) throw hresult_invalid_argument();
        if (state.current || state.starting) throw hresult_illegal_method_call();
        AppPolicyWindowingModel model{};
        check_win32(AppPolicyGetWindowingModel(GetCurrentThreadEffectiveToken(), &model));
        if (model == AppPolicyWindowingModel_Universal)
        {
            CoreApp::Run(make<FrameworkViewSource>(callback).as<winrt::Windows::ApplicationModel::Core::IFrameworkViewSource>());
            return;
        }
        if (model != AppPolicyWindowingModel_ClassicDesktop) throw hresult_error(E_FAIL);
        auto controller = Queue::GetForCurrentThread() ? Controller{ nullptr } : Controller::CreateOnCurrentThread();
        auto queue = Queue::GetForCurrentThread();
        state.starting = true;
        state.mode = Xaml::DispatcherShutdownMode::OnLastWindowClose;
        try
        {
            auto manager = Hosting::implementation::WindowsXamlManager::InitializeForCurrentThread();
            callback(make<ApplicationInitializationCallbackParams>());
            state.starting = false;
            if (!state.current) throw hresult_illegal_method_call();
            state.running = true;
            if (!state.exiting)
                state.current->as<Xaml::IApplicationOverrides>().OnLaunched(make<LaunchActivatedEventArgs>());
            if (!state.exiting)
            {
                state.inLoop = true;
                queue.RunEventLoop();
                state.inLoop = false;
            }
            state.exiting = true;
            manager.Close();
        }
        catch (...)
        {
            if (controller) controller.ShutdownQueue();
            shutdown();
            throw;
        }
        if (controller) controller.ShutdownQueue();
        shutdown();
    }

    Xaml::DispatcherShutdownMode Application::DispatcherShutdownMode()
    {
        if (!Hosting::implementation::WindowsXamlManager::GetForCurrentThread()) throw hresult_wrong_thread();
        return state.mode;
    }

    void Application::DispatcherShutdownMode(Xaml::DispatcherShutdownMode const& value)
    {
        if (!Hosting::implementation::WindowsXamlManager::GetForCurrentThread()) throw hresult_wrong_thread();
        state.mode = value;
    }

    void Application::last_window_closed()
    {
        if (state.mode == Xaml::DispatcherShutdownMode::OnLastWindowClose) exit_desktop_loop();
    }

    void Application::Exit()
    {
        if (state.exiting || state.closingWindows) return;
        if (state.universal)
        {
            CoreApp::Exit();
            state.exiting = true;
            return;
        }
        using Manager = Hosting::implementation::WindowsXamlManager;
        auto manager = Manager::GetForCurrentThread();
        if (!manager) return;
        auto& windows = get_self<Manager>(manager)->windows;
        // Closed can close another window, cancel the close, or create a new
        // window (potentially reusing an HWND). Do not keep inactive windows alive.
        std::vector<weak_ref<Xaml::Window>> snapshot;
        snapshot.reserve(windows.size());
        for (auto const& entry : windows) snapshot.push_back(entry.second.reference);
        state.closingWindows = true;
        struct Reset { ~Reset() { state.closingWindows = false; } } reset;
        for (auto const& weak : snapshot)
            if (auto window = weak.get()) window.Close();

        // In automatic mode the actual destruction of the last HWND signals
        // the loop. A cancelled close or a new window keeps the loop running.
        if (snapshot.empty() || state.mode == Xaml::DispatcherShutdownMode::OnExplicitShutdown)
            exit_desktop_loop();
    }

    Xaml::DebugSettings Application::DebugSettings()
    {
        return settings;
    }

    Xaml::ResourceDictionary Application::Resources()
    {
        if (!state.current) throw hresult_wrong_thread();
        if (!state.resources) state.resources = make<ResourceDictionary>();
        return state.resources;
    }

    void Application::Resources(Xaml::ResourceDictionary const& value)
    {
        if (!state.current) throw hresult_wrong_thread();
        auto old = std::exchange(state.resources, value);
        if (old && old != value) get_self<ResourceDictionary>(old)->refresh();
    }

    void Application::RequestedTheme(Xaml::ApplicationTheme const& value)
    {
        if (state.running) throw hresult_illegal_method_call();
        if (value != Xaml::ApplicationTheme::Dark && value != Xaml::ApplicationTheme::Light)
            throw hresult_invalid_argument();
        theme = value;
    }
}
