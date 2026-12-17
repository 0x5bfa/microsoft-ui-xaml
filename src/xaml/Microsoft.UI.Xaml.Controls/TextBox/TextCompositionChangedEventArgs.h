// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextCompositionChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextCompositionChangedEventArgs : TextCompositionChangedEventArgsT<TextCompositionChangedEventArgs>
    {
        explicit TextCompositionChangedEventArgs(int32_t start, int32_t length) : start(start), length(length) {}
        int32_t StartIndex() const { return start; }
        int32_t Length() const { return length; }
    private:
        int32_t const start;
        int32_t const length;
    };
}
