// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SymbolIconSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SymbolIconSource : generated::SymbolIconSourceT<SymbolIconSource>
    {
        Controls::IconElement CreateIconElementCore() override { return Controls::SymbolIcon(); }
        Identifier GetIconElementPropertyCore(Identifier const&) override;
    };
}
