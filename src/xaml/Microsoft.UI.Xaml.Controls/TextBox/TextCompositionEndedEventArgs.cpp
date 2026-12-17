// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TextCompositionEndedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TextCompositionEndedEventArgs::TextCompositionEndedEventArgs(int32_t start, int32_t length) : start(start), length(length) {}

    int32_t TextCompositionEndedEventArgs::StartIndex() const { return start; }

    int32_t TextCompositionEndedEventArgs::Length() const { return length; }
}
