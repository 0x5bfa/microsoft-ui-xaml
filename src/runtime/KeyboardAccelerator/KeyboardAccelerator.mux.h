// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.KeyboardAccelerator.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct KeyboardAccelerator : generated::KeyboardAcceleratorT<KeyboardAccelerator>
    {
        template<class Base> struct Factory : Base
        {
            Object ActivateInstance() const { return Input::KeyboardAccelerator{}; }
        };

        static bool DefaultIsEnabled() { return true; }
        bool invoke(Xaml::UIElement const& owner);
        hstring display_text();
    };
}
