// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONS)
    void SymbolIcon::prepare()
    {
        IconElement::prepare();
        auto value = glyph();
        if (!family.get()) family.set(Media::FontFamily(L"Segoe UI Symbol"));
        value.FontFamily(family.get());
        value.FontSize(20);
        wchar_t code = wchar_t(Symbol());
        value.Text(hstring(&code, 1));
    }
#else
#include "Controls.SymbolIcon.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    SymbolIcon::SymbolIcon(Controls::Symbol symbol) { Symbol(symbol); }
}
#endif
