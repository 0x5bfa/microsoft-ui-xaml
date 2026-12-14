// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ColorSpectrum.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ColorPicker/ColorHelpers.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ColorSpectrum : generated::ColorSpectrumT<ColorSpectrum>
    {
        using Argb = winrt::Windows::UI::Color;
        using Hsva = winrt::Windows::Foundation::Numerics::float4;
        using PointerArgs = Input::PointerRoutedEventArgs;
        static Argb DefaultColor() { return { 255, 255, 255, 255 }; }
        static Hsva DefaultHsvColor() { return { 0, 0, 1, 1 }; }
        static int DefaultMaxHue() { return 359; }
        static int DefaultMaxSaturation() { return 100; }
        static int DefaultMaxValue() { return 100; }
        static ColorSpectrumComponents DefaultComponents() { return ColorSpectrumComponents::HueSaturation; }

        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnPointerEntered(PointerArgs const&) override;
        void OnPointerExited(PointerArgs const&) override;
        void OnPointerPressed(PointerArgs const&) override;
        void OnPointerMoved(PointerArgs const&) override;
        void OnPointerReleased(PointerArgs const&) override;
        void OnPointerCaptureLost(PointerArgs const&) override;
        void OnPointerCanceled(PointerArgs const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool) override;
        Size ArrangeOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        void update_state(bool) override;
        Rect GetBoundingRectangle();
        void RaiseColorChanged();

    private:
        struct Spectrum;
        struct Bitmap;
        template<class Base> struct SpectrumPart;
        void paint_layers(Surface&, Rect const&, double, std::optional<double> weight);
        Spectrum parameters();
        void UpdateColor(colorpicker::Hsv);
        void UpdateColorFromPoint(PointerArgs const&);
        void UpdateEllipse();
        bool SelectionEllipseShouldBeLight();
        void cancel();
        void assign_brush();
        void complete();
        std::vector<std::unique_ptr<mux::runtime::tracker_ref<Media::LoadedImageSurface>>> surfaces;
        weak_ref<Shapes::Rectangle> rectangle;
        weak_ref<Shapes::Ellipse> ellipse;
        void generate(Spectrum const&, uint32_t);
        void release();

        weak_ref<Xaml::FrameworkElement> inputTarget, sizingGrid, selection;
        weak_ref<Controls::ToolTip> tip;
        std::optional<uint32_t> pointer;
        bool m_isPointerOver{}, m_shouldShowLargeSelection{}, updating{};
        Argb m_oldColor{ DefaultColor() };
        Hsva m_oldHsvColor{ DefaultHsvColor() };
        std::shared_ptr<Bitmap> bitmap;
        winrt::Windows::Foundation::IAsyncAction work{ nullptr };
        uint64_t generation{};
        double side{};
    };
}
