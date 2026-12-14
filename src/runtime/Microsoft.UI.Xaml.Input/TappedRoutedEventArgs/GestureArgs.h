// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    template<class Base>
    struct GestureArgs : Base
    {
        UI::Input::PointerDeviceType device{};
        UI::Input::PointerDeviceType PointerDeviceType() { return device; }
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        winrt::Windows::Foundation::Point GetPosition(Xaml::UIElement const& relative)
        {
            if (!relative) return point;
            auto matrix = Xaml::implementation::UIElement::node(relative).world_transform();
            if (!matrix.Invert()) throw hresult_invalid_argument();
            auto local = matrix.TransformPoint({ point.X, point.Y });
            return { local.x, local.y };
        }
        winrt::Windows::Foundation::Point point{};
        bool handled{};
    };
}
