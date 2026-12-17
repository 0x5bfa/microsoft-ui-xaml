// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.FocusMovementResult.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    FocusMovementResult::FocusMovementResult(bool success) : moved(success) {}

    bool FocusMovementResult::Succeeded() { return moved; }
}
