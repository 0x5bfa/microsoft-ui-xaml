// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONSOURCE)
    FontIconSource::Identifier FontIconSource::GetIconElementPropertyCore(Identifier const& key)
    {
        auto& source = descriptor(key);
        if (&source == &GlyphDescriptor) return Controls::FontIcon::GlyphProperty();
        if (&source == &FontSizeDescriptor) return Controls::FontIcon::FontSizeProperty();
        if (&source == &FontFamilyDescriptor) return Controls::FontIcon::FontFamilyProperty();
        if (&source == &FontWeightDescriptor) return Controls::FontIcon::FontWeightProperty();
        if (&source == &FontStyleDescriptor) return Controls::FontIcon::FontStyleProperty();
        if (&source == &IsTextScaleFactorEnabledDescriptor) return Controls::FontIcon::IsTextScaleFactorEnabledProperty();
        if (&source == &MirroredWhenRightToLeftDescriptor) return Controls::FontIcon::MirroredWhenRightToLeftProperty();
        return IconSource::GetIconElementPropertyCore(key);
    }
#else
#include "Controls.FontIconSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Media::FontFamily FontIconSource::DefaultFontFamily() { return Media::FontFamily(L"Segoe Fluent Icons"); }

    double FontIconSource::DefaultFontSize() { return 20; }

    winrt::Windows::UI::Text::FontWeight FontIconSource::DefaultFontWeight() { return { 400 }; }

    bool FontIconSource::DefaultIsTextScaleFactorEnabled() { return true; }

    Controls::IconElement FontIconSource::CreateIconElementCore() { return Controls::FontIcon(); }
}
#endif
