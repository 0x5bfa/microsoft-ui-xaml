// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Application.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct Application : generated::ApplicationT<Application>
    {
        using Uri = winrt::Windows::Foundation::Uri;
        static void LoadComponent(IInspectable const& component, Uri const& uri,
            Controls::Primitives::ComponentResourceLocation location = {});
    };
}
