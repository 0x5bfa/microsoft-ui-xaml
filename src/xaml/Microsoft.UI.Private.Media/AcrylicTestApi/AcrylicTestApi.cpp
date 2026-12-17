// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Media.AcrylicTestApi.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    AcrylicTestApi::Brush AcrylicTestApi::AcrylicBrush() { return target.get(); }

    void AcrylicTestApi::AcrylicBrush(Brush const& value) { target.set(value); }

    bool AcrylicTestApi::IsUsingAcrylicBrush() { return brush()->usingAcrylic; }

    UI::Composition::CompositionBrush AcrylicTestApi::CompositionBrush() { return brush()->CompositionBrush(); }

    UI::Composition::CompositionBrush AcrylicTestApi::NoiseBrush() { return brush()->noise.get(); }

    void AcrylicTestApi::ForceCreateAcrylicBrush(bool crossFade) { brush()->create(crossFade, true); }

    AcrylicTestApi::Implementation* AcrylicTestApi::brush()
        {
            auto value = target.get();
            if (!value) throw hresult_illegal_method_call();
            return get_self<Implementation>(value);
        }
}
