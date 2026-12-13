// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.InputScopeName.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct InputScopeName : generated::InputScopeNameT<InputScopeName>
    {
        InputScopeName() = default;
        explicit InputScopeName(Input::InputScopeNameValue value) { NameValue(value); }
    };
}
