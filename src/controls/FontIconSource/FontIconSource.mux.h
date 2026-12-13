// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FontIconSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FontIconSource : generated::FontIconSourceT<FontIconSource>
    {
        Controls::IconElement CreateIconElementCore() override { return Controls::FontIcon(); }
        Identifier GetIconElementPropertyCore(Identifier const&) override;
    };
}
