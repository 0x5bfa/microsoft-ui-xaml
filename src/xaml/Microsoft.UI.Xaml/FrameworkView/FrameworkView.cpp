// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkView/FrameworkView.h"
#include "xaml/Microsoft.UI.Xaml/Application/Application.h"
#include "xaml/Microsoft.UI.Xaml/Window/Window.h"
#include "xaml/Microsoft.UI.Xaml/WindowCreatedEventArgs/WindowCreatedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.h"
#include "LaunchActivatedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace
    {
        namespace activation = winrt::Windows::ApplicationModel::Activation;
        using Manager = Hosting::implementation::WindowsXamlManager;

        // Preserve the original launch payload for both the WinUI Arguments
        // property and callers that need the underlying activation contract.
        struct CoreLaunch : LaunchActivatedEventArgsT<CoreLaunch>
        {
            explicit CoreLaunch(activation::LaunchActivatedEventArgs const& value) : launch(value) {}
            hstring Arguments() { return launch.Arguments(); }
            activation::LaunchActivatedEventArgs UWPLaunchActivatedEventArgs() { return launch; }
            activation::LaunchActivatedEventArgs launch;
        };

        void activate(activation::IActivatedEventArgs const& args)
        {
            auto app = Application::Current();
            if (!app) return;
            using Kind = activation::ActivationKind;
            if (args.Kind() == Kind::Launch)
            {
                app.as<Xaml::IApplicationOverrides>().OnLaunched(make<CoreLaunch>(args.as<activation::LaunchActivatedEventArgs>()));
                return;
            }
            auto overrides = app.as<Xaml::IApplicationOverridesFeature_UwpSupportApi>();
            switch (args.Kind())
            {
            case Kind::File: overrides.OnFileActivated(args.as<activation::FileActivatedEventArgs>()); break;
            case Kind::Search: overrides.OnSearchActivated(args.as<activation::SearchActivatedEventArgs>()); break;
            case Kind::ShareTarget: overrides.OnShareTargetActivated(args.as<activation::ShareTargetActivatedEventArgs>()); break;
            case Kind::FileOpenPicker: overrides.OnFileOpenPickerActivated(args.as<activation::FileOpenPickerActivatedEventArgs>()); break;
            case Kind::FileSavePicker: overrides.OnFileSavePickerActivated(args.as<activation::FileSavePickerActivatedEventArgs>()); break;
            case Kind::CachedFileUpdater: overrides.OnCachedFileUpdaterActivated(args.as<activation::CachedFileUpdaterActivatedEventArgs>()); break;
            default: overrides.OnActivated(args); break;
            }
        }
    }

    FrameworkView::~FrameworkView()
    {
        try { Uninitialize(); } catch (...) {}
    }

    void FrameworkView::Initialize(View const& applicationView)
    {
        if (!applicationView) throw hresult_invalid_argument();
        if (view) throw hresult_illegal_method_call();
        if (!UI::Dispatching::DispatcherQueue::GetForCurrentThread()) controller = Controller::CreateOnCurrentThread();
        try
        {
            mainView = application && applicationView.IsMain();
            manager = application ? Application::initialize_view(*application, mainView) :
                Manager::InitializeForCurrentThread();
            view = applicationView;
            activated = view.Activated(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get(); owner && owner->view) activate(args);
            });
        }
        catch (...)
        {
            Uninitialize();
            throw;
        }
    }

    void FrameworkView::check_thread()
    {
        if (!manager) throw hresult_illegal_method_call();
        get_self<Manager>(manager)->verify();
    }

    void FrameworkView::SetWindow(Core const& value)
    {
        check_thread();
        if (!value) throw hresult_invalid_argument();
        if (window || Window::Current()) throw hresult_illegal_method_call();
        auto owner = make_self<Window>(value);
        owner->attach_view();
        window = owner;
        Application::Current().as<Xaml::IApplicationOverridesFeature_UwpSupportApi>().OnWindowCreated(
            make<WindowCreatedEventArgs>(owner.as<Xaml::Window>()));
    }

    void FrameworkView::Load(hstring const&)
    {
        // CoreApplication supplies an entry point, not a XAML resource URI.
        // Content is supplied by the application during activation.
        check_thread();
    }

    void FrameworkView::Run()
    {
        check_thread();
        if (!window || running) throw hresult_illegal_method_call();
        auto dispatcher = window->Dispatcher();
        if (!dispatcher) throw hresult_error(RO_E_CLOSED);
        running = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ running };
        dispatcher.ProcessEvents(winrt::Windows::UI::Core::CoreProcessEventsOption::ProcessUntilQuit);
    }

    void FrameworkView::Uninitialize()
    {
        activated.revoke();
        view = nullptr;
        if (auto owner = std::exchange(window, {})) owner->shutdown();
        if (auto current = std::exchange(manager, nullptr))
        {
            current.Close();
            if (mainView)
            {
                agile_ref<Xaml::Application> released;
                std::scoped_lock lock(application->mutex);
                released = std::exchange(application->current, nullptr);
            }
            if (application) Application::shutdown();
        }
        // An embedding host may own the queue and other live islands.
        if (auto owned = std::exchange(controller, nullptr)) owned.ShutdownQueue();
    }

    FrameworkView::FrameworkView(std::shared_ptr<ViewApplication> value) : application(std::move(value)) {}
}
