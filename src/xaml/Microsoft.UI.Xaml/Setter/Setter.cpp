// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_XBF)
    mux::runtime::Object Setter::resolved_value()
    {
        if (!themeKey.empty()) return fallback.get();
        return mux::runtime::converted_value(mux::runtime::descriptor(Property()).xbfProperty, Value());
    }
#else
#include "Setter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Setter::Setter(Xaml::DependencyProperty const& id, Object const& value) : property(id) { Value(value); }

    Xaml::DependencyProperty Setter::Property() { return property; }

    void Setter::Property(Xaml::DependencyProperty const& value) { check(); property = value; }

    Xaml::TargetPropertyPath Setter::Target() { return target.get(); }

    void Setter::Target(Xaml::TargetPropertyPath const& value) { check(); target.set(value); }

    void Setter::replacing(mux::runtime::Property const&, Object const&, Object const&) { check(); }
}
#endif
