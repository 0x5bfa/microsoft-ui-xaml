// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.FontFamily.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct FontFamily : FontFamilyT<FontFamily>
    {
        explicit FontFamily(hstring const& family) : name(family == L"XamlAutoFontFamily" ? default_name() : family) {}
        static Media::FontFamily XamlAutoFontFamily() { return Media::FontFamily(L"XamlAutoFontFamily"); }
        hstring Source() const { return name; }
        static hstring default_name();
        hstring const name;
    };
}
