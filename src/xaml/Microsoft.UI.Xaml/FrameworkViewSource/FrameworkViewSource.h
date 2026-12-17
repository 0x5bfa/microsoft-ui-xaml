// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "FrameworkViewSource.g.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkView/FrameworkView.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct FrameworkViewSource : FrameworkViewSourceT<FrameworkViewSource>
    {
        FrameworkViewSource() = default;
        explicit FrameworkViewSource(Xaml::ApplicationInitializationCallback const& callback);

        winrt::Windows::ApplicationModel::Core::IFrameworkView CreateView();

    private:
        std::shared_ptr<ViewApplication> application;
    };
}
