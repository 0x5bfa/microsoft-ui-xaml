// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.AcrylicTestApi.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/AcrylicBrush/AcrylicBrush.mux.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct AcrylicTestApi : generated::AcrylicTestApiT<AcrylicTestApi>
    {
        using Brush = UI::Xaml::Media::AcrylicBrush;
        using Implementation = UI::Xaml::Media::implementation::AcrylicBrush;
        Brush AcrylicBrush() { return target.get(); }
        void AcrylicBrush(Brush const& value) { target.set(value); }
        bool IsUsingAcrylicBrush() { return brush()->usingAcrylic; }
        UI::Composition::CompositionBrush CompositionBrush() { return brush()->CompositionBrush(); }
        UI::Composition::CompositionBrush NoiseBrush() { return brush()->noise.get(); }
        void ForceCreateAcrylicBrush(bool crossFade) { brush()->create(crossFade, true); }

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
