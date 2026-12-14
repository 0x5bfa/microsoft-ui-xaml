// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.Italic.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct Italic : generated::ItalicT<Italic>
    {
        Italic() { initialize(FontStyleDescriptor, box_value(winrt::Windows::UI::Text::FontStyle::Italic)); }
    };
}
