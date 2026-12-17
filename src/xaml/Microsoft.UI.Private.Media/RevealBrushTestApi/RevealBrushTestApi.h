// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.RevealBrushTestApi.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Media/RevealBrush/RevealBrush.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct RevealBrushTestApi : generated::RevealBrushTestApiT<RevealBrushTestApi>
    {
        using Brush = UI::Xaml::Media::RevealBrush;
        using Implementation = UI::Xaml::Media::implementation::RevealBrush;
        Brush RevealBrush();
        void RevealBrush(Brush const& value);
        bool IsInFallbackMode();
        bool IsAmbientLightSet();
        bool IsBorderLightSet();
        bool IsHoverLightSet();
        UI::Composition::CompositionBrush CompositionBrush();
        UI::Composition::CompositionBrush NoiseBrush();

    private:
        mux::runtime::tracker_ref<Brush> target{ tracking };
        Implementation* brush();
    };
}
