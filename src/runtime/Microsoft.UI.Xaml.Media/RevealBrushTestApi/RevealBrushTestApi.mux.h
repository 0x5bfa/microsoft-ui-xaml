// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.RevealBrushTestApi.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/RevealBrush/RevealBrush.mux.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct RevealBrushTestApi : generated::RevealBrushTestApiT<RevealBrushTestApi>
    {
        using Brush = UI::Xaml::Media::RevealBrush;
        using Implementation = UI::Xaml::Media::implementation::RevealBrush;
        Brush RevealBrush() { return target.get(); }
        void RevealBrush(Brush const& value) { target.set(value); }
        bool IsInFallbackMode() { return brush()->fallback; }
        bool IsAmbientLightSet() { return brush()->ambientTarget; }
        bool IsBorderLightSet() { return brush()->borderTarget; }
        bool IsHoverLightSet() { return brush()->hoverTarget; }
        UI::Composition::CompositionBrush CompositionBrush() { return brush()->CompositionBrush(); }
        UI::Composition::CompositionBrush NoiseBrush() { return brush()->noise.get(); }

    private:
        mux::runtime::tracker_ref<Brush> target{ tracking };
        Implementation* brush()
        {
            auto value = target.get();
            if (!value) throw hresult_illegal_method_call();
            return get_self<Implementation>(value);
        }
    };
}
