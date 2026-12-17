// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FontIconSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FontIconSource : generated::FontIconSourceT<FontIconSource>
    {
        static Media::FontFamily DefaultFontFamily() { return Media::FontFamily(L"Segoe Fluent Icons"); }
        static double DefaultFontSize() { return 20; }
        static winrt::Windows::UI::Text::FontWeight DefaultFontWeight() { return { 400 }; }
        static bool DefaultIsTextScaleFactorEnabled() { return true; }
        Controls::IconElement CreateIconElementCore() override { return Controls::FontIcon(); }
        Identifier GetIconElementPropertyCore(Identifier const&) override;
    };
}
