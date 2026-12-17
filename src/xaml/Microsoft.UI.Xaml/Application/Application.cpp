// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_STARTUP_1)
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
#elif defined(WINUI_XAML_STARTUP_2)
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
#elif defined(WINUI_XAML_XBF)
    void Application::LoadComponent(IInspectable const& component, Uri const& uri,
        Controls::Primitives::ComponentResourceLocation location)
    {
        if (!component || !uri || uri.SchemeName() != L"ms-appx" || !uri.Host().empty())
            throw hresult_invalid_argument();
        std::wstring path(uri.Path());
        if (path.empty() || path.front() != L'/' || !path.ends_with(L".xaml") ||
            path.find(L"..") != path.npos || path.find_first_of(L"\\:%") != path.npos ||
            path.find(L"//") != path.npos) throw hresult_invalid_argument();
        auto loader = std::make_shared<mux::runtime::Xbf>();
        loader->baseUri = uri;
        if (location == Controls::Primitives::ComponentResourceLocation::Nested)
            if (auto end = path.find(L'/', 1); end != path.npos)
                loader->resourceBase = L"ms-resource://" + hstring(path.substr(0, end)) + L"/Resources/";

        auto xbfPath = path.substr(0, path.size() - 5) + L".xbf";
        auto load = [&](std::span<uint8_t const> bytes)
        {
            mux::runtime::XamlLoadTrace trace(uri);
            loader->load(component, { bytes });
        };
        if (auto candidate = find_xbf(xbfPath))
        {
            if (candidate.Kind() == mrt::ResourceCandidateKind::EmbeddedData)
            {
                auto bytes = candidate.ValueAsBytes();
                if (bytes.size() > maxXbfSize) throw hresult_invalid_argument();
                load({ bytes.data(), bytes.size() });
                return;
            }
            if (candidate.Kind() == mrt::ResourceCandidateKind::FilePath)
            {
                auto bytes = read_xbf(std::wstring(candidate.ValueAsString()));
                load(bytes);
                return;
            }
        }

        wchar_t buffer[32768];
        auto length = GetModuleFileNameW(nullptr, buffer, ARRAYSIZE(buffer));
        if (!length || length >= ARRAYSIZE(buffer)) throw_last_error();
        std::wstring file(buffer, length);
        file.resize(file.find_last_of(L'\\'));
        auto bytes = read_xbf(file + xbfPath);
        load(bytes);
    }
#else
#include "Application.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Xaml::ApplicationTheme Application::RequestedTheme() { return theme; }

    Xaml::FocusVisualKind Application::FocusVisualKind() { return m_FocusVisualKind; }

    void Application::FocusVisualKind(Xaml::FocusVisualKind const& value) { m_FocusVisualKind = value; }

    Xaml::ApplicationHighContrastAdjustment Application::HighContrastAdjustment() { return m_HighContrastAdjustment; }

    void Application::HighContrastAdjustment(Xaml::ApplicationHighContrastAdjustment const& value) { m_HighContrastAdjustment = value; }

    Xaml::ApplicationRequiresPointerMode Application::RequiresPointerMode() { return m_RequiresPointerMode; }

    void Application::RequiresPointerMode(Xaml::ApplicationRequiresPointerMode const& value) { m_RequiresPointerMode = value; }

    void Application::OnLaunched(Xaml::LaunchActivatedEventArgs const&) {}

    void Application::OnWindowCreated(Xaml::WindowCreatedEventArgs const&) {}

    void Application::OnActivated(winrt::Windows::ApplicationModel::Activation::IActivatedEventArgs const&) {}

    void Application::OnFileActivated(winrt::Windows::ApplicationModel::Activation::FileActivatedEventArgs const&) {}

    void Application::OnSearchActivated(winrt::Windows::ApplicationModel::Activation::SearchActivatedEventArgs const&) {}

    void Application::OnShareTargetActivated(winrt::Windows::ApplicationModel::Activation::ShareTargetActivatedEventArgs const&) {}

    void Application::OnFileOpenPickerActivated(winrt::Windows::ApplicationModel::Activation::FileOpenPickerActivatedEventArgs const&) {}

    void Application::OnFileSavePickerActivated(winrt::Windows::ApplicationModel::Activation::FileSavePickerActivatedEventArgs const&) {}

    void Application::OnCachedFileUpdaterActivated(winrt::Windows::ApplicationModel::Activation::CachedFileUpdaterActivatedEventArgs const&) {}

    void Application::OnBackgroundActivated(winrt::Windows::ApplicationModel::Activation::BackgroundActivatedEventArgs const&) {}
}
#endif
