// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "FrameworkViewSource.g.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkView/FrameworkView.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct FrameworkViewSource : FrameworkViewSourceT<FrameworkViewSource>
    {
        FrameworkViewSource() = default;
        explicit FrameworkViewSource(Xaml::ApplicationInitializationCallback const& callback)
            : application(std::make_shared<ViewApplication>(callback)) {}

        winrt::Windows::ApplicationModel::Core::IFrameworkView CreateView()
        {
            return make<FrameworkView>(application).as<winrt::Windows::ApplicationModel::Core::IFrameworkView>();
        }

    private:
        std::shared_ptr<ViewApplication> application;
    };
}
