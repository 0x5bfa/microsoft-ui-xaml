// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "FrameworkView.g.h"
#include "runtime/Window/Window.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct FrameworkView : FrameworkViewT<FrameworkView>
    {
        using View = winrt::Windows::ApplicationModel::Core::CoreApplicationView;
        using Core = winrt::Windows::UI::Core::CoreWindow;
        using Controller = UI::Dispatching::DispatcherQueueController;
        ~FrameworkView();
        void Initialize(View const&);
        void SetWindow(Core const&);
        void Load(hstring const&);
        void Run();
        void Uninitialize();

    private:
        void check_thread();
        Controller controller{ nullptr };
        Hosting::WindowsXamlManager manager{ nullptr };
        View view{ nullptr };
        View::Activated_revoker activated;
        com_ptr<Window> window;
        bool running{};
    };
}
