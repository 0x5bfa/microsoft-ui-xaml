// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "PropertyPath.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    PropertyPath::PropertyPath(hstring const& value) : path(value) {}

    hstring PropertyPath::Path() { return path; }
}
