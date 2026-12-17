// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.RelativeSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    Data::RelativeSourceMode RelativeSource::Mode() { return mode; }

    void RelativeSource::Mode(Data::RelativeSourceMode value) { mode = value; }
}
