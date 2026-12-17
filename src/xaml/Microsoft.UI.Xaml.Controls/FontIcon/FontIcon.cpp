// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONS)
    void FontIcon::prepare()
    {
        IconElement::prepare();
        auto value = glyph();
        value.FontFamily(FontFamily());
        value.FontSize(FontSize());
        value.FontWeight(FontWeight());
        value.FontStyle(FontStyle());
        value.IsTextScaleFactorEnabled(IsTextScaleFactorEnabled());
        value.Text(Glyph());
    }
#else
#include "Controls.FontIcon.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Media::FontFamily FontIcon::DefaultFontFamily() { return Media::FontFamily(L"Segoe Fluent Icons"); }

    double FontIcon::DefaultFontSize() { return 20; }

    winrt::Windows::UI::Text::FontWeight FontIcon::DefaultFontWeight() { return { 400 }; }

    bool FontIcon::DefaultIsTextScaleFactorEnabled() { return true; }
}
#endif
