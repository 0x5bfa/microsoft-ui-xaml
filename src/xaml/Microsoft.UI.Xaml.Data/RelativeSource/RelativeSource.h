// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"

#include "Data.RelativeSource.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct RelativeSource : RelativeSourceT<RelativeSource, Xaml::implementation::DependencyObject>
    {
        Data::RelativeSourceMode Mode();
        void Mode(Data::RelativeSourceMode value);
        Data::RelativeSourceMode mode{};
    };
}
