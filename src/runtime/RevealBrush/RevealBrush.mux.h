// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.RevealBrush.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct RevealBrush : generated::RevealBrushT<RevealBrush>
    {
        static winrt::Windows::UI::Color DefaultColor() { return { 0, 255, 255, 255 }; }
    };
}
