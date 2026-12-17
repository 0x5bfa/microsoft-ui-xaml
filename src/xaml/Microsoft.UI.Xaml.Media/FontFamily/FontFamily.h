// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.FontFamily.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct FontFamily : FontFamilyT<FontFamily>
    {
        explicit FontFamily(hstring const& family);
        static Media::FontFamily XamlAutoFontFamily();
        hstring Source() const;
        static hstring default_name();
        hstring const name;
    };
}
