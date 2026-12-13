// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "RoutedEvent.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct RoutedEvent : RoutedEventT<RoutedEvent>
    {
        explicit RoutedEvent(std::wstring_view value) : name(value) {}
        std::wstring_view name;
    };
}
