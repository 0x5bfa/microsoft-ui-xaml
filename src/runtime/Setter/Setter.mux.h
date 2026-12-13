// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Setter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct Setter : generated::SetterT<Setter>
    {
        Setter() = default;
        Setter(Xaml::DependencyProperty const& id, Object const& value) : property(id) { Value(value); }
        Xaml::DependencyProperty Property() { return property; }
        void Property(Xaml::DependencyProperty const& value) { check(); property = value; }
        Xaml::TargetPropertyPath Target() { return target.get(); }
        void Target(Xaml::TargetPropertyPath const& value) { check(); target.set(value); }
        void replacing(mux::runtime::Property const&, Object const&, Object const&) override { check(); }
        Object resolved_value();
        hstring themeKey;
        mux::runtime::tracker_ref<Object> fallback{ tracking };
        Xaml::DependencyProperty property{ nullptr };
        mux::runtime::tracker_ref<Xaml::TargetPropertyPath> target{ tracking };
    };
}
