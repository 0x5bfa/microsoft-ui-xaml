// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Setter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct Setter : generated::SetterT<Setter>
    {
        Setter() = default;
        Setter(Xaml::DependencyProperty const& id, Object const& value);
        Xaml::DependencyProperty Property();
        void Property(Xaml::DependencyProperty const& value);
        Xaml::TargetPropertyPath Target();
        void Target(Xaml::TargetPropertyPath const& value);
        void replacing(mux::runtime::Property const&, Object const&, Object const&) override;
        Object resolved_value();
        hstring themeKey;
        mux::runtime::tracker_ref<Object> fallback{ tracking };
        Xaml::DependencyProperty property{ nullptr };
        mux::runtime::tracker_ref<Xaml::TargetPropertyPath> target{ tracking };
    };
}
