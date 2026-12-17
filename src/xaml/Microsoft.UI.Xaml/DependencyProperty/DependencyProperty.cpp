// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DependencyProperty.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    DependencyProperty::DependencyProperty(mux::runtime::Property const& descriptor) noexcept : info(descriptor) {}

    winrt::Windows::Foundation::IInspectable DependencyProperty::UnsetValue() { return mux::runtime::unset_value(); }

    Xaml::DependencyProperty DependencyProperty::Register(hstring const& name, TypeName const& type,
            TypeName const& owner, Xaml::PropertyMetadata const& metadata)
    {
            return mux::runtime::register_property(name, type, owner, metadata, false);
        }

    Xaml::DependencyProperty DependencyProperty::RegisterAttached(hstring const& name, TypeName const& type,
            TypeName const& owner, Xaml::PropertyMetadata const& metadata)
    {
            return mux::runtime::register_property(name, type, owner, metadata, true);
        }

    Xaml::PropertyMetadata DependencyProperty::GetMetadata(TypeName const&) { return mux::runtime::metadata(info); }
}
