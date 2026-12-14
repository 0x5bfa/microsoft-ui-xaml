// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "FrameworkView.g.h"
#include "runtime/Microsoft.UI.Xaml/Window/Window.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    // A CoreApplication may request additional views on other apartments.
    // Only the main view consumes the initialization callback.
    struct ViewApplication
    {
        explicit ViewApplication(Xaml::ApplicationInitializationCallback const& value) : callback(value) {}
        std::mutex mutex;
        agile_ref<Xaml::ApplicationInitializationCallback> callback;
        agile_ref<Xaml::Application> current;
    };

    struct FrameworkView : FrameworkViewT<FrameworkView>
    {
        using View = winrt::Windows::ApplicationModel::Core::CoreApplicationView;
        using Core = winrt::Windows::UI::Core::CoreWindow;
        using Controller = UI::Dispatching::DispatcherQueueController;
        explicit FrameworkView(std::shared_ptr<ViewApplication> value = {}) : application(std::move(value)) {}
        ~FrameworkView();
        void Initialize(View const&);
        void SetWindow(Core const&);
        void Load(hstring const&);
        void Run();
        void Uninitialize();

    private:
        void check_thread();
        std::shared_ptr<ViewApplication> application;
        Controller controller{ nullptr };
        Hosting::WindowsXamlManager manager{ nullptr };
        View view{ nullptr };
        View::Activated_revoker activated;
        com_ptr<Window> window;
        bool running{}, mainView{};
    };
}
