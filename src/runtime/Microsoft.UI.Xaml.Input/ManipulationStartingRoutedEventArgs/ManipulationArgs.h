// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    template<class Base> struct ManipulationArgs : Base
    {
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        Xaml::UIElement Container() { return container.get(); }
        mux::runtime::tracker_ref<Xaml::UIElement> container{ this->tracking };

    private:
        bool handled{};
    };

    struct ManipulationSample
    {
        winrt::Windows::Foundation::Point position{};
        UI::Input::PointerDeviceType device{};
        UI::Input::ManipulationDelta delta{ {}, 1 }, cumulative{ {}, 1 };
        UI::Input::ManipulationVelocities velocities{};
        bool inertial{};
    };

    template<class Base> struct ManipulationMotionArgs : ManipulationArgs<Base>
    {
        UI::Input::PointerDeviceType PointerDeviceType() { return sample.device; }
        winrt::Windows::Foundation::Point Position() { return sample.position; }
        UI::Input::ManipulationDelta Cumulative() { return sample.cumulative; }
        UI::Input::ManipulationVelocities Velocities() { return sample.velocities; }
        ManipulationSample sample;
    };
}
