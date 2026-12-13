// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.Underline.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct Underline : generated::UnderlineT<Underline>
    {
        Underline() { initialize(TextDecorationsDescriptor, box_value(winrt::Windows::UI::Text::TextDecorations::Underline)); }
    };
}
