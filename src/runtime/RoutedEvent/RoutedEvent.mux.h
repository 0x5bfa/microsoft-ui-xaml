// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "RoutedEvent.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DependencyObject;
    struct RoutedEvent : RoutedEventT<RoutedEvent>
    {
        using Add = event_token (*)(DependencyObject&, std::wstring_view, mux::runtime::Object const&, bool);
        RoutedEvent(std::wstring_view value, Add callback) : name(value), add(callback) {}
        static Xaml::RoutedEvent get(std::wstring_view, Add);
        Add add;
        std::wstring_view name;
    };
}
