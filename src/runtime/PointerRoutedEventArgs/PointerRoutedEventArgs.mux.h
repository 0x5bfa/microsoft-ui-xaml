// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.PointerRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct PointerRoutedEventArgs : PointerRoutedEventArgsT<PointerRoutedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        Input::Pointer Pointer() { return pointer; }
        Input::Pointer pointer{ nullptr };
        winrt::Windows::System::VirtualKeyModifiers KeyModifiers() { return {}; }
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        bool IsGenerated() { return false; }
        UI::Input::PointerPoint GetCurrentPoint(Xaml::UIElement const&) { return point; }
        auto GetIntermediatePoints(Xaml::UIElement const&)
        {
            auto result = single_threaded_vector<UI::Input::PointerPoint>();
            if (point) result.Append(point);
            return result;
        }
        UI::Input::PointerPoint point{ nullptr };
        bool handled{};
    };
}
