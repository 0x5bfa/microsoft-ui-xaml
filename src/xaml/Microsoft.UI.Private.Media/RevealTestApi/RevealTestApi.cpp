// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Media/RevealTestApi/RevealTestApi.h"
#include "xaml/Microsoft.UI.Private.Media/RevealBorderLight/RevealBorderLight.h"
#include "xaml/Microsoft.UI.Private.Media/RevealHoverLight/RevealHoverLight.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    namespace
    {
        template<class T, class V>
        auto implementation_of(V const& value)
        {
            if (!value) throw hresult_invalid_argument();
            return get_self<T>(value);
        }
    }

    RevealTestApi::Spot RevealTestApi::BackgroundLight()
    {
        // The tuning surface exposes a separate spotlight for each theme.
        static thread_local weak_ref<Spot> proxies[2];
        auto& proxy = proxies[theme == Theme::Light ? 0 : 1];
        auto compositor = UI::Xaml::Media::CompositionTarget::GetCompositorForCurrentThread();
        auto value = proxy.get();
        if (!value || value.Compositor() != compositor)
        {
            value = compositor.CreateSpotLight();
            value.InnerConeAngleInDegrees(0);
            value.OuterConeAngleInDegrees(0);
            value.ConstantAttenuation(2);
            value.LinearAttenuation(.5f);
            value.InnerConeColor({ 255, 0, 0, 0 });
            value.OuterConeColor({ 255, 0, 0, 0 });
            proxy = value;
        }
        (theme == Theme::Light ? light : dark).set(value);
        return value;
    }

    RevealTestApi::Light RevealTestApi::BorderLight() { return RevealBorderLight::find(theme, false); }
    RevealTestApi::Light RevealTestApi::BorderWideLight() { return RevealBorderLight::find(theme, true); }
    double RevealTestApi::BackgroundLightMinSize() { return RevealHoverLight::minSize; }
    void RevealTestApi::BackgroundLightMinSize(double value) { RevealHoverLight::minSize = float(value); }
    double RevealTestApi::BackgroundLightMaxSize() { return RevealHoverLight::maxSize; }
    void RevealTestApi::BackgroundLightMaxSize(double value) { RevealHoverLight::maxSize = float(value); }

    RevealTestApi::Spot RevealTestApi::GetSpotLight(Light const& value)
    {
        if (!value) throw hresult_invalid_argument();
        return value.as<UI::Xaml::Media::IXamlLightProtected>().CompositionLight().as<Spot>();
    }

    UI::Composition::ExpressionAnimation RevealTestApi::GetHoverLightOffsetExpression(Media::RevealHoverLight const& value)
    {
        return implementation_of<RevealHoverLight>(value)->offset.get();
    }

    bool RevealTestApi::BorderLight_ShouldBeOn(Media::RevealBorderLight const& value)
    {
        return implementation_of<RevealBorderLight>(value)->on;
    }

    bool RevealTestApi::HoverLight_ShouldBeOn(Media::RevealHoverLight const& value)
    {
        return implementation_of<RevealHoverLight>(value)->on;
    }

    bool RevealTestApi::HoverLight_IsPressed(Media::RevealHoverLight const& value)
    {
        return implementation_of<RevealHoverLight>(value)->pressed;
    }

    bool RevealTestApi::HoverLight_IsPointerOver(Media::RevealHoverLight const& value)
    {
        return implementation_of<RevealHoverLight>(value)->pointerOver;
    }

    RevealTestApi::Theme RevealTestApi::TargetTheme() { return theme; }

    void RevealTestApi::TargetTheme(Theme const& value) { theme = value; }

    Media::RevealBorderLight RevealTestApi::GetAsRevealBorderLight(Light const& value) { return value.as<Media::RevealBorderLight>(); }

    Media::RevealHoverLight RevealTestApi::GetAsRevealHoverLight(Light const& value) { return value.as<Media::RevealHoverLight>(); }
}
