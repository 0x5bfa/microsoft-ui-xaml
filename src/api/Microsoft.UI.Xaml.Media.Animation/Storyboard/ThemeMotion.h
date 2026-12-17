// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct Motion
    {
        using Value = mux::runtime::Object;
        using Sample = std::function<Value(double, Value const&)>;
        Xaml::UIElement target;
        Xaml::DependencyProperty property;
        Sample sample;
    };

    std::optional<std::vector<Motion>> theme_motion(Animation::Timeline const& item, Xaml::FrameworkElement const& scope,
        Xaml::DependencyObject const& inherited, bool steady);
}
