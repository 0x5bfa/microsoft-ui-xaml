// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.Bold.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct Bold : generated::BoldT<Bold>
    {
        Bold() { initialize(FontWeightDescriptor, box_value(winrt::Windows::UI::Text::FontWeight{ 700 })); }
    };
}
