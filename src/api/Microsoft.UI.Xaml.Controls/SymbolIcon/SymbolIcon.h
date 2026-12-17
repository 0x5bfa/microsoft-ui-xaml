// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SymbolIcon.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SymbolIcon : generated::SymbolIconT<SymbolIcon>
    {
        SymbolIcon() = default;
        explicit SymbolIcon(Controls::Symbol symbol) { Symbol(symbol); }
        void prepare() override;
        mux::runtime::tracker_ref<Media::FontFamily> family{ tracking };
    };
}
