// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Media.RevealBrushTestApi.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    RevealBrushTestApi::Brush RevealBrushTestApi::RevealBrush() { return target.get(); }

    void RevealBrushTestApi::RevealBrush(Brush const& value) { target.set(value); }

    bool RevealBrushTestApi::IsInFallbackMode() { return brush()->fallback; }

    bool RevealBrushTestApi::IsAmbientLightSet() { return brush()->ambientTarget; }

    bool RevealBrushTestApi::IsBorderLightSet() { return brush()->borderTarget; }

    bool RevealBrushTestApi::IsHoverLightSet() { return brush()->hoverTarget; }

    UI::Composition::CompositionBrush RevealBrushTestApi::CompositionBrush() { return brush()->CompositionBrush(); }

    UI::Composition::CompositionBrush RevealBrushTestApi::NoiseBrush() { return brush()->noise.get(); }

    RevealBrushTestApi::Implementation* RevealBrushTestApi::brush()
        {
            auto value = target.get();
            if (!value) throw hresult_illegal_method_call();
            return get_self<Implementation>(value);
        }
}
