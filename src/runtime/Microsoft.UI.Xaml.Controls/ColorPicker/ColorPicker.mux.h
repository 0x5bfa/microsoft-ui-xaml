// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ColorPicker.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ColorPicker/ColorHelpers.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ColorPicker : generated::ColorPickerT<ColorPicker>
    {
        using Rgb = colorpicker::Rgb;
        using Hsv = colorpicker::Hsv;

        static winrt::Windows::UI::Color DefaultColor() { return { 255, 255, 255, 255 }; }
        static int DefaultMaxHue() { return 359; }
        static int DefaultMaxSaturation() { return 100; }
        static int DefaultMaxValue() { return 100; }
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Vertical; }
        static Controls::ColorSpectrumComponents DefaultColorSpectrumComponents() { return Controls::ColorSpectrumComponents::HueSaturation; }
        static bool DefaultIsAlphaSliderVisible() { return true; }
        static bool DefaultIsAlphaTextInputVisible() { return true; }
        static bool DefaultIsColorChannelTextInputVisible() { return true; }
        static bool DefaultIsColorPreviewVisible() { return true; }
        static bool DefaultIsColorSliderVisible() { return true; }
        static bool DefaultIsColorSpectrumVisible() { return true; }
        static bool DefaultIsHexInputVisible() { return true; }

        void OnApplyTemplate() override;
        Visual default_content() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void changing_root(bool live) override;
        void update_state(bool transitions) override { UpdateVisualState(transitions); }

    private:
        struct Handlers
        {
            Primitives::ColorSpectrum::ColorChanged_revoker colorSpectrumColorChanged;
            Element::SizeChanged_revoker colorSpectrumSizeChanged;
            Element::SizeChanged_revoker colorPreviewRectangleGridSizeChanged;
            Primitives::RangeBase::ValueChanged_revoker thirdDimensionSliderValueChanged;
            Primitives::RangeBase::ValueChanged_revoker alphaSliderValueChanged;
            Element::SizeChanged_revoker alphaSliderBackgroundRectangleSizeChanged;
            Primitives::ToggleButton::Checked_revoker moreButtonAsToggleButtonChecked;
            Primitives::ToggleButton::Unchecked_revoker moreButtonAsToggleButtonUnchecked;
            Primitives::ButtonBase::Click_revoker moreButtonClick;
            Primitives::Selector::SelectionChanged_revoker colorRepresentationComboBoxSelectionChanged;
            Controls::TextBox::TextChanging_revoker redTextBoxTextChanging;
            Visual::GotFocus_revoker redTextBoxGotFocus;
            Visual::LostFocus_revoker redTextBoxLostFocus;
            Controls::TextBox::TextChanging_revoker greenTextBoxTextChanging;
            Visual::GotFocus_revoker greenTextBoxGotFocus;
            Visual::LostFocus_revoker greenTextBoxLostFocus;
            Controls::TextBox::TextChanging_revoker blueTextBoxTextChanging;
            Visual::GotFocus_revoker blueTextBoxGotFocus;
            Visual::LostFocus_revoker blueTextBoxLostFocus;
            Controls::TextBox::TextChanging_revoker hueTextBoxTextChanging;
            Visual::GotFocus_revoker hueTextBoxGotFocus;
            Visual::LostFocus_revoker hueTextBoxLostFocus;
            Controls::TextBox::TextChanging_revoker saturationTextBoxTextChanging;
            Visual::GotFocus_revoker saturationTextBoxGotFocus;
            Visual::LostFocus_revoker saturationTextBoxLostFocus;
            Controls::TextBox::TextChanging_revoker valueTextBoxTextChanging;
            Visual::GotFocus_revoker valueTextBoxGotFocus;
            Visual::LostFocus_revoker valueTextBoxLostFocus;
            Controls::TextBox::TextChanging_revoker alphaTextBoxTextChanging;
            Visual::GotFocus_revoker alphaTextBoxGotFocus;
            Visual::LostFocus_revoker alphaTextBoxLostFocus;
            Controls::TextBox::TextChanging_revoker hexTextBoxTextChanging;
            Visual::GotFocus_revoker hexTextBoxGotFocus;
            Visual::LostFocus_revoker hexTextBoxLostFocus;
        } handlers;

        int64_t checkerToken{};
        void disconnect();
        void sync_spectrum();
        void update_default_parts();
        void checker(Media::ImageBrush const&, Element const&, size_t);
        winrt::Windows::Foundation::IAsyncAction tasks[2]{ nullptr, nullptr };
        uint64_t revisions[2]{};

        void OnCheckerColorChanged(Xaml::DependencyObject const& o, Xaml::DependencyProperty const& p);

        // Size changed event handlers
        void OnColorPreviewRectangleGridSizeChanged(winrt::Windows::Foundation::IInspectable const& sender, Xaml::SizeChangedEventArgs const& args);
        void OnAlphaSliderBackgroundRectangleSizeChanged(winrt::Windows::Foundation::IInspectable const& sender, Xaml::SizeChangedEventArgs const& args);

        // ColorSpectrum event handlers
        void OnColorSpectrumColorChanged(const Controls::Primitives::ColorSpectrum& sender, const Controls::ColorChangedEventArgs& args);
        void OnColorSpectrumSizeChanged(const winrt::Windows::Foundation::IInspectable& sender, const Xaml::SizeChangedEventArgs& args);

        // Slider event handlers
        void OnThirdDimensionSliderValueChanged(winrt::Windows::Foundation::IInspectable const& sender, Controls::Primitives::RangeBaseValueChangedEventArgs const& args);
        void OnAlphaSliderValueChanged(winrt::Windows::Foundation::IInspectable const& sender, Controls::Primitives::RangeBaseValueChangedEventArgs const& args);

        // More button event handlers
        void OnMoreButtonClicked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnMoreButtonChecked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnMoreButtonUnchecked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);

        // Color representation ComboBox event handler
        void OnColorRepresentationComboBoxSelectionChanged(winrt::Windows::Foundation::IInspectable const& sender, Controls::SelectionChangedEventArgs const& args);

        // General TextBox event handlers
        void OnTextBoxGotFocus(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnTextBoxLostFocus(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);

        // RGB TextBox event handlers
        void OnRgbTextChanging(Controls::TextBox const& sender, Controls::TextBoxTextChangingEventArgs const& args);

        // HSV TextBox event handlers
        void OnHueTextChanging(Controls::TextBox const& sender, Controls::TextBoxTextChangingEventArgs const& args);
        void OnSaturationTextChanging(Controls::TextBox const& sender, Controls::TextBoxTextChangingEventArgs const& args);
        void OnValueTextChanging(Controls::TextBox const& sender, Controls::TextBoxTextChangingEventArgs const& args);

        // Alpha TextBox event handler
        void OnAlphaTextChanging(Controls::TextBox const& sender, Controls::TextBoxTextChangingEventArgs const& args);

        // Hex TextBox event handler
        void OnHexTextChanging(Controls::TextBox const& sender, Controls::TextBoxTextChangingEventArgs const& args);

        // Helper functions
        void UpdateVisualState(bool useTransitions);

        static void AddGradientStop(const Media::LinearGradientBrush& brush, double offset, Hsv hsvColor, double alpha);

        winrt::Windows::UI::Color GetCheckerColor();

        enum class ColorUpdateReason
        {
            InitializingColor,
            ColorPropertyChanged,
            ColorSpectrumColorChanged,
            ThirdDimensionSliderChanged,
            AlphaSliderChanged,
            RgbTextBoxChanged,
            HsvTextBoxChanged,
            AlphaTextBoxChanged,
            HexTextBoxChanged,
        };

        void InitializeColor();
        void UpdateColor(const Rgb &rgb, ColorUpdateReason reason);
        void UpdateColor(const Hsv &hsv, ColorUpdateReason reason);
        void UpdateColor(double alpha, ColorUpdateReason reason);
        void SetColorAndUpdateControls(ColorUpdateReason reason);

        void UpdatePreviousColorRectangle();

        void UpdateColorControls(ColorUpdateReason reason);

        void UpdateThirdDimensionSlider();
        void SetThirdDimensionSliderChannel();
        void UpdateAlphaSlider();

        void CreateColorPreviewCheckeredBackground();
        void CreateAlphaSliderCheckeredBackground();

        Rgb GetRgbColorFromTextBoxes();
        Hsv GetHsvColorFromTextBoxes();
        winrt::hstring GetCurrentHexValue();

        Rgb ApplyConstraintsToRgbColor(const Rgb &rgb);

        void UpdateMoreButton();

        bool m_updatingColor{ false };
        bool m_updatingControls{ false };
        Rgb m_currentRgb{ 1.0, 1.0, 1.0 };
        Hsv m_currentHsv{ 0.0, 0.0, 1.0 };
        winrt::hstring m_currentHex{ L"#FFFFFFFF" };
        double m_currentAlpha{ 1.0 };

        winrt::hstring m_previousString{ L"" };
        bool m_isFocusedTextBoxValid{ false };

        bool m_textEntryGridOpened{ false };

        // Template parts
        mux::runtime::tracker_ref<Controls::Primitives::ColorSpectrum> m_colorSpectrum{ tracking };

        mux::runtime::tracker_ref<Controls::Grid> m_colorPreviewRectangleGrid{ tracking };
        mux::runtime::tracker_ref<Shapes::Rectangle> m_colorPreviewRectangle{ tracking };
        mux::runtime::tracker_ref<Shapes::Rectangle> m_previousColorRectangle{ tracking };
        mux::runtime::tracker_ref<Media::ImageBrush> m_colorPreviewRectangleCheckeredBackgroundImageBrush{ tracking };

        mux::runtime::tracker_ref<Controls::Primitives::ColorPickerSlider> m_thirdDimensionSlider{ tracking };
        mux::runtime::tracker_ref<Media::LinearGradientBrush> m_thirdDimensionSliderGradientBrush{ tracking };

        mux::runtime::tracker_ref<Controls::Primitives::ColorPickerSlider> m_alphaSlider{ tracking };
        mux::runtime::tracker_ref<Media::LinearGradientBrush> m_alphaSliderGradientBrush{ tracking };
        mux::runtime::tracker_ref<Shapes::Rectangle> m_alphaSliderBackgroundRectangle{ tracking };
        mux::runtime::tracker_ref<Media::ImageBrush> m_alphaSliderCheckeredBackgroundImageBrush{ tracking };

        mux::runtime::tracker_ref<Controls::Primitives::ButtonBase> m_moreButton{ tracking };
        mux::runtime::tracker_ref<Controls::TextBlock> m_moreButtonLabel{ tracking };

        mux::runtime::tracker_ref<Controls::ComboBox> m_colorRepresentationComboBox{ tracking };
        mux::runtime::tracker_ref<Controls::TextBox> m_redTextBox{ tracking };
        mux::runtime::tracker_ref<Controls::TextBox> m_greenTextBox{ tracking };
        mux::runtime::tracker_ref<Controls::TextBox> m_blueTextBox{ tracking };
        mux::runtime::tracker_ref<Controls::TextBox> m_hueTextBox{ tracking };
        mux::runtime::tracker_ref<Controls::TextBox> m_saturationTextBox{ tracking };
        mux::runtime::tracker_ref<Controls::TextBox> m_valueTextBox{ tracking };
        mux::runtime::tracker_ref<Controls::TextBox> m_alphaTextBox{ tracking };
        mux::runtime::tracker_ref<Controls::TextBox> m_hexTextBox{ tracking };

        mux::runtime::tracker_ref<Controls::ComboBoxItem> m_RgbComboBoxItem{ tracking };
        mux::runtime::tracker_ref<Controls::ComboBoxItem> m_HsvComboBoxItem{ tracking };
        mux::runtime::tracker_ref<Controls::TextBlock> m_redLabel{ tracking };
        mux::runtime::tracker_ref<Controls::TextBlock> m_greenLabel{ tracking };
        mux::runtime::tracker_ref<Controls::TextBlock> m_blueLabel{ tracking };
        mux::runtime::tracker_ref<Controls::TextBlock> m_hueLabel{ tracking };
        mux::runtime::tracker_ref<Controls::TextBlock> m_saturationLabel{ tracking };
        mux::runtime::tracker_ref<Controls::TextBlock> m_valueLabel{ tracking };
        mux::runtime::tracker_ref<Controls::TextBlock> m_alphaLabel{ tracking };

        mux::runtime::tracker_ref<Media::SolidColorBrush> m_checkerColorBrush{ tracking };
    };
}
