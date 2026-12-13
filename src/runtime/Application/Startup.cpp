// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/DebugSettings/DebugSettings.mux.h"
#include "runtime/Application/Application.mux.h"
#include "runtime/ApplicationInitializationCallbackParams/ApplicationInitializationCallbackParams.mux.h"
#include "runtime/FontFamily/FontFamily.mux.h"
#include "runtime/LaunchActivatedEventArgs/LaunchActivatedEventArgs.mux.h"
#include "runtime/ResourceDictionary/ResourceDictionary.mux.h"
#include "runtime/WindowsXamlManager/WindowsXamlManager.mux.h"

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

        struct ApplicationThread
        {
            Xaml::Application current{ nullptr };
            Xaml::ResourceDictionary system{ nullptr };
            bool attemptedSystemLoad{};
            bool starting{}, running{}, exiting{};
        };
        thread_local ApplicationThread state;
    }

    Application::Application()
    {
        using namespace winrt::Windows::UI::ViewManagement;
        auto background = UISettings().GetColorValue(UIColorType::Background);
        theme = background.R + background.G + background.B < 384 ?
            Xaml::ApplicationTheme::Dark : Xaml::ApplicationTheme::Light;
    }

    Application::App Application::Current() { return state.current; }

    void Application::attach(App const& app)
    {
        if (state.current) throw hresult_illegal_method_call();
        state.current = app;
    }

    void Application::initialize_island()
    {
        if (state.starting || state.current) return;
        auto app = make<Application>();
        app.DispatcherShutdownMode(Xaml::DispatcherShutdownMode::OnExplicitShutdown);
        attach(app);
    }

    Xaml::ResourceDictionary Application::system_resources()
    {
        if (!state.current || state.attemptedSystemLoad) return state.system;
        state.attemptedSystemLoad = true;
        auto resources = make<ResourceDictionary>();
        try { resources.Source(Uri(L"ms-appx:///System/ThemeResources.xaml")); }
        catch (hresult_error const& error)
        {
            // A standalone host can run without the product theme payload.
            if (error.code() == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)) return nullptr;
            state.attemptedSystemLoad = false;
            throw;
        }
        state.system = resources;
        return resources;
    }

    void Application::shutdown()
    {
        state = {};
    }

    void Application::Start(Xaml::ApplicationInitializationCallback const& callback)
    {
        if (!callback) throw hresult_invalid_argument();
        if (state.current || state.starting) throw hresult_illegal_method_call();
        auto controller = Queue::GetForCurrentThread() ? Controller{ nullptr } : Controller::CreateOnCurrentThread();
        auto queue = Queue::GetForCurrentThread();
        state.starting = true;
        try
        {
            auto manager = Hosting::implementation::WindowsXamlManager::InitializeForCurrentThread();
            callback(make<ApplicationInitializationCallbackParams>());
            state.starting = false;
            if (!state.current) throw hresult_illegal_method_call();
            state.running = true;
            if (!state.exiting)
                state.current.as<Xaml::IApplicationOverrides>().OnLaunched(make<LaunchActivatedEventArgs>());
            if (!state.exiting) queue.RunEventLoop();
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

    void Application::Exit()
    {
        if (state.exiting) return;
        state.exiting = true;
        if (state.running)
        {
            auto queue = Queue::GetForCurrentThread();
            if (!queue) throw hresult_wrong_thread();
            queue.EnqueueEventLoopExit();
        }
    }

    Xaml::DebugSettings Application::DebugSettings()
    {
        if (!settings) settings = make<implementation::DebugSettings>();
        return settings;
    }

    Xaml::ResourceDictionary Application::Resources()
    {
        if (!resources) resources = make<ResourceDictionary>();
        return resources;
    }

    void Application::Resources(Xaml::ResourceDictionary const& value)
    {
        auto old = std::exchange(resources, value);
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
