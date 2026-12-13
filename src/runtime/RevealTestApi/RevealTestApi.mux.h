// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Media.RevealTestApi.mux.g.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    struct RevealTestApi : generated::RevealTestApiT<RevealTestApi>
    {
        using Theme = UI::Xaml::ApplicationTheme;
        using Light = UI::Xaml::Media::XamlLight;
        using Spot = UI::Composition::SpotLight;
        Theme TargetTheme() { return theme; }
        void TargetTheme(Theme const& value) { theme = value; }
        Spot BackgroundLight();
        Light BorderLight();
        Light BorderWideLight();
        double BackgroundLightMinSize();
        void BackgroundLightMinSize(double);
        double BackgroundLightMaxSize();
        void BackgroundLightMaxSize(double);
        Spot GetSpotLight(Light const&);
        UI::Composition::ExpressionAnimation GetHoverLightOffsetExpression(Media::RevealHoverLight const&);
        Media::RevealBorderLight GetAsRevealBorderLight(Light const& value) { return value.as<Media::RevealBorderLight>(); }
        Media::RevealHoverLight GetAsRevealHoverLight(Light const& value) { return value.as<Media::RevealHoverLight>(); }
        bool BorderLight_ShouldBeOn(Media::RevealBorderLight const&);
        bool HoverLight_ShouldBeOn(Media::RevealHoverLight const&);
        bool HoverLight_IsPressed(Media::RevealHoverLight const&);
        bool HoverLight_IsPointerOver(Media::RevealHoverLight const&);

    private:
        Theme theme{};
        mux::runtime::tracker_ref<Spot> light{ tracking }, dark{ tracking };
    };
}
