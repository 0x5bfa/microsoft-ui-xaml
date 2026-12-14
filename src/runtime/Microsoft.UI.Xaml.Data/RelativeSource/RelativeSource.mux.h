// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"

#include "Data.RelativeSource.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct RelativeSource : RelativeSourceT<RelativeSource, Xaml::implementation::DependencyObject>
    {
        Data::RelativeSourceMode Mode() { return mode; }
        void Mode(Data::RelativeSourceMode value) { mode = value; }
        Data::RelativeSourceMode mode{};
    };
}
