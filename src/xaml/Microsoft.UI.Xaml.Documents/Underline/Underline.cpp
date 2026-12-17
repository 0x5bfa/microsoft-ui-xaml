// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Documents.Underline.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    Underline::Underline() { initialize(TextDecorationsDescriptor, box_value(winrt::Windows::UI::Text::TextDecorations::Underline)); }
}
