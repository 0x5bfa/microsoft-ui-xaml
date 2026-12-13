// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextBlock.mux.g.h"
#include <dwrite_1.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextBlock : generated::TextBlockT<TextBlock>
    {
        static double DefaultFontSize() { return 14; }
        static winrt::Windows::UI::Text::FontWeight DefaultFontWeight() { return { 400 }; }
        static auto DefaultFontStretch() { return winrt::Windows::UI::Text::FontStretch::Normal; }
        static auto DefaultTextWrapping() { return Xaml::TextWrapping::NoWrap; }
        static auto DefaultTextAlignment() { return Xaml::TextAlignment::Left; }
        static auto DefaultHorizontalTextAlignment() { return Xaml::TextAlignment::Left; }
        static bool DefaultIsColorFontEnabled() { return true; }
        static bool DefaultIsTextScaleFactorEnabled() { return true; }
        static Media::FontFamily DefaultFontFamily() { return Media::FontFamily::XamlAutoFontFamily(); }
        static Media::Brush DefaultForeground() { return Media::SolidColorBrush({ 255, 0, 0, 0 }); }

        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        void changed(Property const&) override;
        double BaselineOffset() const { return baseline; }

    private:
        Size format(Size);
        com_ptr<IDWriteTextLayout> layout;
        Size constraint{}, desired{};
        double baseline{};
        bool trimmed{};
    };
}
