// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.InputManager.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct InputManager
    {
        using Manager = Hosting::implementation::WindowsXamlManager;
        static LastInputDeviceType GetLastInputDeviceType()
        {
            if (auto current = Manager::GetForCurrentThread()) return get_self<Manager>(current)->lastInput;
            return LastInputDeviceType::None;
        }

        static void record(LastInputDeviceType type)
        {
            if (auto current = Manager::GetForCurrentThread()) get_self<Manager>(current)->lastInput = type;
        }
    };
}
