// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_BRUSHANIMATION)
    void Brush::StartAnimation(Animation const& value) { animate(*this, value, true); }
    void Brush::StopAnimation(Animation const& value) { animate(*this, value, false); }

    void Brush::PopulatePropertyInfo(hstring const& name, Info const& info)
    {
        if (!info) throw hresult_invalid_argument();
        overridable().PopulatePropertyInfoOverride(name, info);
    }

    void Brush::PopulatePropertyInfoOverride(hstring const& name, Info const& info)
    {
        auto linear = get_strong().try_as<Media::LinearGradientBrush>();
        if (!linear || !info) throw hresult_invalid_argument();
        auto source = get_self<LinearGradientBrush>(linear)->animation_source();
        source.as<comp::IAnimationObject>().PopulatePropertyInfo(property_name(name), info);
    }
#else
#include "Media.Brush.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    void Brush::changed(Property const& property)
    {
            invalidated(property.name == L"GradientStops");
        }
}
#endif
