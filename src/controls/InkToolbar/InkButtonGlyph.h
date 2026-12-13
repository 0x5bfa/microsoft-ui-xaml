// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::ink
{
    // Use the same glyphs and dimensions as the bundled toolbar styles when
    // the host has not loaded the theme dictionary.
    inline Controls::TextBlock GlyphText(wchar_t const* glyph)
    {
        Controls::TextBlock text;
        text.FontFamily(Media::FontFamily(L"Segoe MDL2 Assets"));
        text.FontSize(20);
        text.Text(glyph);
        text.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        text.VerticalAlignment(Xaml::VerticalAlignment::Center);
        return text;
    }

    inline Controls::Grid Glyph(wchar_t const* glyph)
    {
        Controls::Grid root;
        root.Width(36);
        root.Height(36);
        auto text = GlyphText(glyph);
        text.Name(L"Content");
        root.Children().Append(text);
        return root;
    }
}
