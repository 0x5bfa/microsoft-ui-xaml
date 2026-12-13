// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "FrameworkViewSource.g.h"
#include "runtime/FrameworkView/FrameworkView.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct FrameworkViewSource : FrameworkViewSourceT<FrameworkViewSource>
    {
        winrt::Windows::ApplicationModel::Core::IFrameworkView CreateView()
        {
            return make<FrameworkView>().as<winrt::Windows::ApplicationModel::Core::IFrameworkView>();
        }
    };
}
