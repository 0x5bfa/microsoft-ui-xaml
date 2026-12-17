// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TextCompositionChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TextCompositionChangedEventArgs::TextCompositionChangedEventArgs(int32_t start, int32_t length) : start(start), length(length) {}

    int32_t TextCompositionChangedEventArgs::StartIndex() const { return start; }

    int32_t TextCompositionChangedEventArgs::Length() const { return length; }
}
