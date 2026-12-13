// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.BitmapIconSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct BitmapIconSource : generated::BitmapIconSourceT<BitmapIconSource>
    {
        static bool DefaultShowAsMonochrome() { return true; }
        Controls::IconElement CreateIconElementCore() override { return Controls::BitmapIcon(); }
        Identifier GetIconElementPropertyCore(Identifier const&) override;
    };
}
