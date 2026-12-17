// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Documents.Italic.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    Italic::Italic() { initialize(FontStyleDescriptor, box_value(winrt::Windows::UI::Text::FontStyle::Italic)); }
}
