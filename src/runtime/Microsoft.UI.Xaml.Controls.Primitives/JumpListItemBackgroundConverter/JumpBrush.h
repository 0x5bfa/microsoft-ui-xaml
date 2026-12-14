// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Application/Application.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    inline Media::Brush jump_brush(hstring const& name)
    {
        auto key = box_value(name);
        if (auto app = Xaml::implementation::Application::Current())
            if (auto resources = app.Resources(); resources && resources.HasKey(key))
                return resources.Lookup(key).as<Media::Brush>();
        if (auto resources = Xaml::implementation::Application::system_resources(); resources && resources.HasKey(key))
            return resources.Lookup(key).as<Media::Brush>();
        return nullptr;
    }
}
