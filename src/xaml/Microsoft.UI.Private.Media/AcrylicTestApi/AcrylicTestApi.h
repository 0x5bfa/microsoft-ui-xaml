// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.AcrylicTestApi.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Media/AcrylicBrush/AcrylicBrush.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct AcrylicTestApi : generated::AcrylicTestApiT<AcrylicTestApi>
    {
        using Brush = UI::Xaml::Media::AcrylicBrush;
        using Implementation = UI::Xaml::Media::implementation::AcrylicBrush;
        Brush AcrylicBrush();
        void AcrylicBrush(Brush const& value);
        bool IsUsingAcrylicBrush();
        UI::Composition::CompositionBrush CompositionBrush();
        UI::Composition::CompositionBrush NoiseBrush();
        void ForceCreateAcrylicBrush(bool crossFade);

    private:
        mux::runtime::tracker_ref<Brush> target{ tracking };
        Implementation* brush();
    };
}
