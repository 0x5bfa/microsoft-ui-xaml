// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.InputManager.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    LastInputDeviceType InputManager::GetLastInputDeviceType()
    {
            if (auto current = Manager::GetForCurrentThread()) return get_self<Manager>(current)->lastInput;
            return LastInputDeviceType::None;
        }

    void InputManager::record(LastInputDeviceType type)
    {
            if (auto current = Manager::GetForCurrentThread()) get_self<Manager>(current)->lastInput = type;
        }
}
