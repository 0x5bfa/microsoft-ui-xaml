// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"

#include "Data.BindingOperations.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct BindingOperations : BindingOperationsT<BindingOperations>
    {
        static void SetBinding(Xaml::DependencyObject const& target, Xaml::DependencyProperty const& dp,
            Data::BindingBase const& binding);
    };
}
