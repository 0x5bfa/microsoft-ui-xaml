// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DependencyProperty.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DependencyProperty : DependencyPropertyT<DependencyProperty>
    {
        using TypeName = mux::runtime::TypeName;
        explicit DependencyProperty(mux::runtime::Property const& descriptor) noexcept;
        mux::runtime::Property const& info;
        static IInspectable UnsetValue();

        static Xaml::DependencyProperty Register(hstring const& name, TypeName const& type,
            TypeName const& owner, Xaml::PropertyMetadata const& metadata);
        static Xaml::DependencyProperty RegisterAttached(hstring const& name, TypeName const& type,
            TypeName const& owner, Xaml::PropertyMetadata const& metadata);
        Xaml::PropertyMetadata GetMetadata(TypeName const&);
    };
}
