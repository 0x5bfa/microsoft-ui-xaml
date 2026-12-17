// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.KeyboardAcceleratorInvokedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct KeyboardAcceleratorInvokedEventArgs : mux::runtime::Tracked<KeyboardAcceleratorInvokedEventArgs,
        KeyboardAcceleratorInvokedEventArgsT<KeyboardAcceleratorInvokedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        KeyboardAcceleratorInvokedEventArgs(Xaml::DependencyObject const& element, Input::KeyboardAccelerator const& accelerator);

        bool Handled();
        void Handled(bool value);
        Xaml::DependencyObject Element();
        Input::KeyboardAccelerator KeyboardAccelerator();

    private:
        bool m_handled{};
        mux::runtime::tracker_ref<Xaml::DependencyObject> m_element{ tracking };
        mux::runtime::tracker_ref<Input::KeyboardAccelerator> m_accelerator{ tracking };
    };
}
