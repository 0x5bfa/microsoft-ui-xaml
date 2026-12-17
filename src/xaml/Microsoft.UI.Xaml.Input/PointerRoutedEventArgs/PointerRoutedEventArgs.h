// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "xaml/hosting/Host.h"

#include "Input.PointerRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct PointerRoutedEventArgs : PointerRoutedEventArgsT<PointerRoutedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        Input::Pointer Pointer();
        Input::Pointer pointer{ nullptr };
        mux::runtime::Modifiers KeyModifiers();
        bool Handled();
        void Handled(bool value);
        bool IsGenerated();
        UI::Input::PointerPoint GetCurrentPoint(Xaml::UIElement const&);
        winrt::Windows::Foundation::Collections::IVector<UI::Input::PointerPoint> GetIntermediatePoints(Xaml::UIElement const&);
        mux::runtime::Points samples;
        winrt::weak_ref<Xaml::Controls::Primitives::FlyoutBase> dismissedFlyout;
        mux::runtime::Modifiers modifiers{};
        bool handled{};
    };
}
