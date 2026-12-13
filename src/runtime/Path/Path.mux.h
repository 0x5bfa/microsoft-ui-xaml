// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Path.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Path : generated::PathT<Path>
    {
        Outline outline(Size, Subscriptions& changes) override
        {
            return mux::runtime::geometry::snapshot(Data(), changes);
        }
    };
}
