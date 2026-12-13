// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::animated
{
    namespace composition = winrt::Microsoft::UI::Composition;
    using Color = winrt::Windows::UI::Color;
    using Animated = winrt::Microsoft::UI::Xaml::Controls::IAnimatedVisual;
    using Markers = winrt::Windows::Foundation::Collections::IMapView<winrt::hstring, double>;
    using Compositor = composition::Compositor;

    template<class Base>
    struct Source : Base
    {
        explicit Source(Color foreground) : color(foreground) {}

        void SetColorProperty(winrt::hstring const& key, Color value)
        {
            if (key != L"Foreground") return;
            color = value;
            if (properties) set_color();
        }

    protected:
        template<class Animation>
        Animated create(Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
        {
            diagnostics = nullptr;
            if (!Animation::IsRuntimeCompatible()) return nullptr;
            if (!properties || properties.Compositor() != compositor)
            {
                properties = compositor.CreatePropertySet();
                set_color();
            }
            return winrt::make<Animation>(compositor, properties);
        }

    private:
        void set_color()
        {
            properties.InsertVector4(L"Foreground", { float(color.R), float(color.G), float(color.B), float(color.A) });
        }
        Color color;
        composition::CompositionPropertySet properties{ nullptr };
    };
}
