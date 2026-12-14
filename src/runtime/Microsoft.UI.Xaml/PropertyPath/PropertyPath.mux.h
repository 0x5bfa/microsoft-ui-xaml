// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"

#include "PropertyPath.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct PropertyPath : PropertyPathT<PropertyPath, DependencyObject>
    {
        explicit PropertyPath(hstring const& value) : path(value) {}
        hstring Path() { return path; }
        hstring path;
    };
}
