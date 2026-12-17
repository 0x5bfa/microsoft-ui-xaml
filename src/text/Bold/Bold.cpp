// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Documents.Bold.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    Bold::Bold() { initialize(FontWeightDescriptor, box_value(winrt::Windows::UI::Text::FontWeight{ 700 })); }
}
