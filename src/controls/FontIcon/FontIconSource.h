// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FontIconSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FontIconSource : generated::FontIconSourceT<FontIconSource>
    {
        static Media::FontFamily DefaultFontFamily();
        static double DefaultFontSize();
        static winrt::Windows::UI::Text::FontWeight DefaultFontWeight();
        static bool DefaultIsTextScaleFactorEnabled();
        Controls::IconElement CreateIconElementCore() override;
        Identifier GetIconElementPropertyCore(Identifier const&) override;
    };
}
