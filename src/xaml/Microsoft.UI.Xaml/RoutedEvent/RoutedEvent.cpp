// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PROPERTY)
    Xaml::RoutedEvent RoutedEvent::get(std::wstring_view name, Add add)
    {
        return mux::runtime::event_id(name, add);
    }
#else
#include "RoutedEvent.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    RoutedEvent::RoutedEvent(std::wstring_view value, Add callback) : name(value), add(callback) {}
}
#endif
