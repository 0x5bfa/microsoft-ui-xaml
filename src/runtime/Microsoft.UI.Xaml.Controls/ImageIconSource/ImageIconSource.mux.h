// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ImageIconSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ImageIconSource : generated::ImageIconSourceT<ImageIconSource>
    {
        Controls::IconElement CreateIconElementCore() override { return Controls::ImageIcon(); }
        Identifier GetIconElementPropertyCore(Identifier const&) override;
    };
}
