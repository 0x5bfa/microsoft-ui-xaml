// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media/LinearGradientBrush/LinearGradientBrush.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    namespace comp = UI::Composition;

    // Keep the animation target independent of a particular element's bounds.
    // Each rendered gradient binds to the same compositor properties.
#define WINUI_XAML_BRUSHANIMATION
#include "xaml/Microsoft.UI.Xaml.Media/LinearGradientBrush/LinearGradientBrush.cpp"
#undef WINUI_XAML_BRUSHANIMATION

    static hstring property_name(hstring const& path)
    {
        std::wstring_view text{ path };
        auto end = text.find(L'.');
        auto name = text.substr(0, end);
        auto suffix = end == text.npos ? std::wstring_view{} : text.substr(end);
        if (name == L"Translation") return hstring(std::wstring(L"Offset").append(suffix));
        if (name == L"Rotation" && suffix.empty()) return L"RotationAngleInDegrees";
        if (name == L"Scale" || name == L"CenterPoint" || name == L"TransformMatrix") return path;
        throw hresult_invalid_argument();
    }

    static void animate(Brush& brush, Brush::Animation const& animation, bool start)
    {
        if (!animation) throw hresult_invalid_argument();
        auto linear = brush.get_strong().try_as<Media::LinearGradientBrush>();
        if (!linear) throw hresult_invalid_argument();
        auto source = get_self<LinearGradientBrush>(linear)->animation_source();
        auto apply = [&](comp::CompositionAnimation const& part)
        {
            auto name = property_name(part.Target());
            if (start) source.StartAnimation(name, part);
            else source.StopAnimation(name);
        };
        if (auto part = animation.try_as<comp::CompositionAnimation>()) apply(part);
        else if (auto group = animation.try_as<comp::CompositionAnimationGroup>())
        {
            for (auto const& part : group) apply(part);
        }
        else throw hresult_invalid_argument();
    }

#define WINUI_XAML_BRUSHANIMATION
#include "xaml/Microsoft.UI.Xaml.Media/Brush/Brush.cpp"
#undef WINUI_XAML_BRUSHANIMATION
}
