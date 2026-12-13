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
        text.FontSize(16);
        text.Text(glyph);
        text.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        text.VerticalAlignment(Xaml::VerticalAlignment::Center);
        return text;
    }

    inline Controls::Grid Glyph(wchar_t const* glyph, bool withExtension = false)
    {
        Controls::Grid root;
        root.Width(36);
        root.Height(36);
        auto text = GlyphText(glyph);
        text.Name(L"Content");
        root.Children().Append(text);
        if (withExtension)
        {
            auto extension = GlyphText(L"\uE96E");
            extension.Name(L"InkExtension");
            extension.FontSize(10);
            extension.IsHitTestVisible(false);
            extension.Visibility(Xaml::Visibility::Collapsed);
            Automation::AutomationProperties::SetAccessibilityView(extension, Automation::Peers::AccessibilityView::Raw);
            root.Children().Append(extension);
        }
        return root;
    }

    inline void UpdateExtension(Xaml::DependencyObject const& part, bool visible,
        Controls::InkToolbarButtonFlyoutPlacement direction, bool rtl)
    {
        auto glyph = part.try_as<Controls::TextBlock>();
        if (!glyph) return;
        glyph.Visibility(visible ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        if (!visible) return;

        using Placement = Controls::InkToolbarButtonFlyoutPlacement;
        if (direction == Placement::Left || direction == Placement::Right)
        {
            bool left = (direction == Placement::Left) != rtl;
            glyph.Text(left ? L"\uE96F" : L"\uE970");
            glyph.HorizontalAlignment(left ? HorizontalAlignment::Left : HorizontalAlignment::Right);
            glyph.VerticalAlignment(VerticalAlignment::Center);
            glyph.Margin(left ? Thickness{ 2, 0, 0, 0 } : Thickness{ 0, 0, 2, 0 });
        }
        else
        {
            bool top = direction == Placement::Top;
            glyph.Text(top ? L"\uE96D" : L"\uE96E");
            glyph.HorizontalAlignment(HorizontalAlignment::Center);
            glyph.VerticalAlignment(top ? VerticalAlignment::Top : VerticalAlignment::Bottom);
            glyph.Margin(top ? Thickness{ 0, 2, 0, 0 } : Thickness{});
        }
    }
}
