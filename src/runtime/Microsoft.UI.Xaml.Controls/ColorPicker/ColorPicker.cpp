// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ColorPicker/ColorPicker.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ColorPickerSlider/ColorPickerSlider.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ColorPicker/ColorChangedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace colorpicker;

    namespace
    {
        struct ChangeGuard
        {
            explicit ChangeGuard(bool& value) : flag(value), previous(std::exchange(value, true)) {}
            ~ChangeGuard() { flag = previous; }
            bool& flag;
            bool previous;
        };
    }

    void ColorPicker::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &MinHueDescriptor || &key == &MaxHueDescriptor ||
            &key == &MinSaturationDescriptor || &key == &MaxSaturationDescriptor ||
            &key == &MinValueDescriptor || &key == &MaxValueDescriptor)
        {
            auto limit = &key == &MinHueDescriptor || &key == &MaxHueDescriptor ? 359 : 100;
            auto value = unbox_value<int>(next);
            if (value < 0 || value > limit)
                throw hresult_invalid_argument(hstring(key.name) + L" must be between 0 and " + to_hstring(limit) + L".");
        }
    }

    void ColorPicker::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) disconnect();
        Control::replaced(key, old, next);
        if (key.owner != L"Microsoft.UI.Xaml.Controls.ColorPicker") return;
        if (&key == &ColorDescriptor)
        {
            auto before = unbox_value<winrt::Windows::UI::Color>(old);
            auto after = unbox_value<winrt::Windows::UI::Color>(next);
            if (!m_updatingColor || after != ColorFromRgba(m_currentRgb, m_currentAlpha))
            {
                m_currentRgb = RgbFromColor(after);
                m_currentAlpha = after.A / 255.;
                m_currentHsv = RgbToHsv(m_currentRgb);
                m_currentHex = GetCurrentHexValue();
                UpdateColorControls(ColorUpdateReason::ColorPropertyChanged);
            }
            if (before != after)
            {
                using Args = Controls::ColorChangedEventArgs;
                using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::ColorPicker, Args>;
                raise<Handler>(L"Microsoft.UI.Xaml.Controls.ColorPicker.ColorChanged",
                    self().as<Controls::ColorPicker>(), make<ColorChangedEventArgs>(before, after));
            }
            return;
        }

        ChangeGuard guard(m_updatingControls);
        if (!Template()) sync_spectrum();
        if (&key == &PreviousColorDescriptor) UpdatePreviousColorRectangle();
        if (&key == &IsAlphaEnabledDescriptor)
        {
            m_currentHex = GetCurrentHexValue();
            if (auto text = m_hexTextBox.get())
            {
                if (!Template()) text.MaxLength(IsAlphaEnabled() ? 9 : 7);
                text.Text(m_currentHex);
            }
        }
        if (&key == &ColorSpectrumComponentsDescriptor)
        {
            SetThirdDimensionSliderChannel();
            UpdateThirdDimensionSlider();
        }

        auto hsv = m_currentHsv;
        if (&key == &MinHueDescriptor || &key == &MaxHueDescriptor)
            hsv.h = std::max(double(MinHue()), std::min(hsv.h, double(MaxHue())));
        else if (&key == &MinSaturationDescriptor || &key == &MaxSaturationDescriptor)
            hsv.s = std::max(MinSaturation() / 100., std::min(hsv.s, MaxSaturation() / 100.));
        else if (&key == &MinValueDescriptor || &key == &MaxValueDescriptor)
            hsv.v = std::max(MinValue() / 100., std::min(hsv.v, MaxValue() / 100.));
        else
        {
            UpdateVisualState(true);
            return;
        }

        UpdateColor(hsv, ColorUpdateReason::ColorPropertyChanged);
    }

    void ColorPicker::sync_spectrum()
    {
        if (auto spectrum = m_colorSpectrum.get())
        {
            spectrum.MinHue(MinHue());
            spectrum.MaxHue(MaxHue());
            spectrum.MinSaturation(MinSaturation());
            spectrum.MaxSaturation(MaxSaturation());
            spectrum.MinValue(MinValue());
            spectrum.MaxValue(MaxValue());
            spectrum.Shape(ColorSpectrumShape());
            spectrum.Components(ColorSpectrumComponents());
            spectrum.CornerRadius(CornerRadius());
        }
    }

    void ColorPicker::UpdateVisualState(bool useTransitions)
    {
        if (!applied) return;
        if (!Template())
        {
            update_default_parts();
            return;
        }
        auto control = self().as<Controls::Control>();
        winrt::Windows::Foundation::IReference<winrt::Windows::UI::Color> previousColor = PreviousColor();
        bool isAlphaEnabled = IsAlphaEnabled();
        bool isColorSpectrumVisible = IsColorSpectrumVisible();
        const bool isVerticalOrientation = Orientation() == Controls::Orientation::Vertical;

        const wchar_t *previousColorStateName;

        if (isColorSpectrumVisible)
        {
            previousColorStateName = previousColor ? L"PreviousColorVisibleVertical" : L"PreviousColorCollapsedVertical";
        }
        else
        {
            previousColorStateName = previousColor ? L"PreviousColorVisibleHorizontal" : L"PreviousColorCollapsedHorizontal";
        }

        Xaml::VisualStateManager::GoToState(control, isColorSpectrumVisible ? L"ColorSpectrumVisible" : L"ColorSpectrumCollapsed", useTransitions);
        Xaml::VisualStateManager::GoToState(control, previousColorStateName, useTransitions);
        Xaml::VisualStateManager::GoToState(control, IsColorPreviewVisible() ? L"ColorPreviewVisible" : L"ColorPreviewCollapsed", useTransitions);
        Xaml::VisualStateManager::GoToState(control, IsColorSliderVisible() ? L"ThirdDimensionSliderVisible" : L"ThirdDimensionSliderCollapsed", useTransitions);
        Xaml::VisualStateManager::GoToState(control, isAlphaEnabled && IsAlphaSliderVisible() ? L"AlphaSliderVisible" : L"AlphaSliderCollapsed", useTransitions);
        // More button is disabled in horizontal orientation; only respect IsMoreButtonVisible states when switching to Vertical orientation.
        Xaml::VisualStateManager::GoToState(control, IsMoreButtonVisible() && isVerticalOrientation ? L"MoreButtonVisible" : L"MoreButtonCollapsed", useTransitions);
        Xaml::VisualStateManager::GoToState(control, !IsMoreButtonVisible() || m_textEntryGridOpened || !isVerticalOrientation ? L"TextEntryGridVisible" : L"TextEntryGridCollapsed", useTransitions);

        if (auto&& colorRepresentationComboBox = m_colorRepresentationComboBox.get())
        {
            Xaml::VisualStateManager::GoToState(control, colorRepresentationComboBox.SelectedIndex() == 0 ? L"RgbSelected" : L"HsvSelected", useTransitions);
        }

        Xaml::VisualStateManager::GoToState(control, IsColorChannelTextInputVisible() ? L"ColorChannelTextInputVisible" : L"ColorChannelTextInputCollapsed", useTransitions);
        Xaml::VisualStateManager::GoToState(control, isAlphaEnabled && IsAlphaTextInputVisible() ? L"AlphaTextInputVisible" : L"AlphaTextInputCollapsed", useTransitions);
        Xaml::VisualStateManager::GoToState(control, IsHexInputVisible() ? L"HexInputVisible" : L"HexInputCollapsed", useTransitions);
        Xaml::VisualStateManager::GoToState(control, isAlphaEnabled ? L"AlphaEnabled" : L"AlphaDisabled", useTransitions);
        Xaml::VisualStateManager::GoToState(control, isVerticalOrientation ? L"Vertical" : L"Horizontal", useTransitions);

    }

    void ColorPicker::InitializeColor()
    {
        auto color = Color();

        m_currentRgb = Rgb(color.R / 255.0, color.G / 255.0, color.B / 255.0);
        m_currentHsv = RgbToHsv(m_currentRgb);
        m_currentAlpha = color.A / 255.0;
        m_currentHex = GetCurrentHexValue();

        SetColorAndUpdateControls(ColorUpdateReason::InitializingColor);
    }

    void ColorPicker::UpdateColor(const Rgb &rgb, ColorUpdateReason reason)
    {
        m_currentRgb = rgb;
        m_currentHsv = RgbToHsv(m_currentRgb);
        m_currentHex = GetCurrentHexValue();

        SetColorAndUpdateControls(reason);
    }

    void ColorPicker::UpdateColor(const Hsv &hsv, ColorUpdateReason reason)
    {
        m_currentHsv = hsv;
        m_currentRgb = HsvToRgb(hsv);
        m_currentHex = GetCurrentHexValue();

        SetColorAndUpdateControls(reason);
    }

    void ColorPicker::UpdateColor(double alpha, ColorUpdateReason reason)
    {
        m_currentAlpha = alpha;
        m_currentHex = GetCurrentHexValue();

        SetColorAndUpdateControls(reason);
    }

    void ColorPicker::SetColorAndUpdateControls(ColorUpdateReason reason)
    {
        ChangeGuard updatingColor(m_updatingColor);

        Color(ColorFromRgba(m_currentRgb, m_currentAlpha));
        UpdateColorControls(reason);
    }

    void ColorPicker::UpdatePreviousColorRectangle()
    {
        if (auto&& previousColorRectangle = m_previousColorRectangle.get())
        {
            winrt::Windows::Foundation::IReference<winrt::Windows::UI::Color> previousColor = PreviousColor();

            if (previousColor)
            {
                previousColorRectangle.Fill(Media::SolidColorBrush(previousColor.Value()));
            }
            else
            {
                previousColorRectangle.Fill(nullptr);
            }
        }
    }

    void ColorPicker::UpdateColorControls(ColorUpdateReason reason)
    {
        // If we're updating the controls internally, we don't want to execute any of the controls'
        // event handlers, because that would then update the color, which would update the color controls,
        // and then we'd be in an infinite loop.
        ChangeGuard updatingControls(m_updatingControls);
        if (auto slider = m_thirdDimensionSlider.get())
            get_self<Primitives::implementation::ColorPickerSlider>(slider)->picker_color(m_currentHsv);

        // We pass in the reason why we're updating the color controls because
        // we don't want to re-update any control that was the cause of this update.
        // For example, if a user selected a color on the ColorSpectrum, then we
        // don't want to update the ColorSpectrum's color based on this change.
        if (reason != ColorUpdateReason::ColorSpectrumColorChanged && m_colorSpectrum.get())
        {
            m_colorSpectrum.get().HsvColor(winrt::Windows::Foundation::Numerics::float4{ static_cast<float>(m_currentHsv.h), static_cast<float>(m_currentHsv.s), static_cast<float>(m_currentHsv.v), static_cast<float>(m_currentAlpha) });
        }

        if (auto&& colorPreviewRectangle = m_colorPreviewRectangle.get())
        {
            auto color = Color();

            colorPreviewRectangle.Fill(Media::SolidColorBrush(color));
        }

        if (reason != ColorUpdateReason::ThirdDimensionSliderChanged && m_thirdDimensionSlider.get())
        {
            UpdateThirdDimensionSlider();
        }

        if (reason != ColorUpdateReason::AlphaSliderChanged && m_alphaSlider.get())
        {
            UpdateAlphaSlider();
        }

        {
            if (reason != ColorUpdateReason::RgbTextBoxChanged)
            {
                if (auto&& redTextBox = m_redTextBox.get())
                {
                    redTextBox.Text(std::to_wstring(static_cast<int>(round(m_currentRgb.r * 255))));
                }

                if (auto&& greenTextBox = m_greenTextBox.get())
                {
                    greenTextBox.Text(std::to_wstring(static_cast<int>(round(m_currentRgb.g * 255))));
                }

                if (auto&& blueTextBox = m_blueTextBox.get())
                {
                    blueTextBox.Text(std::to_wstring(static_cast<int>(round(m_currentRgb.b * 255))));
                }
            }

            if (reason != ColorUpdateReason::HsvTextBoxChanged)
            {
                if (auto&& hueTextBox = m_hueTextBox.get())
                {
                    hueTextBox.Text(std::to_wstring(static_cast<int>(round(m_currentHsv.h))));
                }

                if (auto&& saturationTextBox = m_saturationTextBox.get())
                {
                    saturationTextBox.Text(std::to_wstring(static_cast<int>(round(m_currentHsv.s * 100))));
                }

                if (auto&& valueTextBox = m_valueTextBox.get())
                {
                    valueTextBox.Text(std::to_wstring(static_cast<int>(round(m_currentHsv.v * 100))));
                }
            }

            if (reason != ColorUpdateReason::AlphaTextBoxChanged)
            {
                if (auto&& alphaTextBox = m_alphaTextBox.get())
                {
                    alphaTextBox.Text(std::to_wstring(static_cast<int>(round(m_currentAlpha * 100))) + std::wstring(L"%"));
                }
            }

            if (reason != ColorUpdateReason::HexTextBoxChanged)
            {
                if (auto&& hexTextBox = m_hexTextBox.get())
                {
                    hexTextBox.Text(m_currentHex);
                }
            }

        }
    }

    void ColorPicker::OnColorSpectrumColorChanged(const Controls::Primitives::ColorSpectrum& sender, const Controls::ColorChangedEventArgs& /*args*/)
    {
        // If we're updating controls, then this is being raised in response to that,
        // so we'll ignore it.
        if (m_updatingControls)
        {
            return;
        }

        auto hsvColor = sender.HsvColor();
        UpdateColor(Hsv(hsv::GetHue(hsvColor), hsv::GetSaturation(hsvColor), hsv::GetValue(hsvColor)), ColorUpdateReason::ColorSpectrumColorChanged);
    }

    void ColorPicker::OnColorSpectrumSizeChanged(const winrt::Windows::Foundation::IInspectable& sender, const Xaml::SizeChangedEventArgs& args)
    {
        // Since the ColorPicker is arranged vertically, the ColorSpectrum's height can be whatever we want it to be -
        // the width is the limiting factor.  Since we want it to always be a square, we'll set its height to whatever its width is.
        if (args.NewSize().Width != args.PreviousSize().Width)
        {
            sender.as<Controls::Primitives::ColorSpectrum>().Height(args.NewSize().Width);
        }
    }

    void ColorPicker::OnCheckerColorChanged(Xaml::DependencyObject const& o, Xaml::DependencyProperty const& p)
    {
        CreateColorPreviewCheckeredBackground();
        CreateAlphaSliderCheckeredBackground();
    }

    void ColorPicker::OnColorPreviewRectangleGridSizeChanged(winrt::Windows::Foundation::IInspectable const& /*sender*/, Xaml::SizeChangedEventArgs const& /*args*/)
    {
        CreateColorPreviewCheckeredBackground();
    }

    void ColorPicker::OnAlphaSliderBackgroundRectangleSizeChanged(winrt::Windows::Foundation::IInspectable const& /*sender*/, Xaml::SizeChangedEventArgs const& /*args*/)
    {
        CreateAlphaSliderCheckeredBackground();
    }

    void ColorPicker::OnThirdDimensionSliderValueChanged(winrt::Windows::Foundation::IInspectable const& /*sender*/, Controls::Primitives::RangeBaseValueChangedEventArgs const& /*args*/)
    {
        // If we're in the process of updating controls in response to a color change,
        // then we don't want to do anything in response to a control being updated,
        // since otherwise we'll get into an infinite loop of updating.
        if (m_updatingControls)
        {
            return;
        }

        Controls::ColorSpectrumComponents components = ColorSpectrumComponents();

        double h = m_currentHsv.h;
        double s = m_currentHsv.s;
        double v = m_currentHsv.v;

        switch (components)
        {
        case Controls::ColorSpectrumComponents::HueValue:
        case Controls::ColorSpectrumComponents::ValueHue:
            s = m_thirdDimensionSlider.get().Value() / 100.0;
            break;

        case Controls::ColorSpectrumComponents::HueSaturation:
        case Controls::ColorSpectrumComponents::SaturationHue:
            v = m_thirdDimensionSlider.get().Value() / 100.0;
            break;

        case Controls::ColorSpectrumComponents::ValueSaturation:
        case Controls::ColorSpectrumComponents::SaturationValue:
            h = m_thirdDimensionSlider.get().Value();
            break;
        }

        UpdateColor(Hsv(h, s, v), ColorUpdateReason::ThirdDimensionSliderChanged);
    }

    void ColorPicker::OnAlphaSliderValueChanged(winrt::Windows::Foundation::IInspectable const& /*sender*/, Controls::Primitives::RangeBaseValueChangedEventArgs const& /*args*/)
    {
        // If we're in the process of updating controls in response to a color change,
        // then we don't want to do anything in response to a control being updated,
        // since otherwise we'll get into an infinite loop of updating.
        if (m_updatingControls)
        {
            return;
        }

        UpdateColor(m_alphaSlider.get().Value() / 100.0, ColorUpdateReason::AlphaSliderChanged);
    }

    void ColorPicker::OnMoreButtonClicked(winrt::Windows::Foundation::IInspectable const& /*sender*/, Xaml::RoutedEventArgs const& /*args*/)
    {
        m_textEntryGridOpened = !m_textEntryGridOpened;
        UpdateMoreButton();
    }

    void ColorPicker::OnMoreButtonChecked(winrt::Windows::Foundation::IInspectable const& /*sender*/, Xaml::RoutedEventArgs const& /*args*/)
    {
        m_textEntryGridOpened = true;
        UpdateMoreButton();
    }

    void ColorPicker::OnMoreButtonUnchecked(winrt::Windows::Foundation::IInspectable const& /*sender*/, Xaml::RoutedEventArgs const& /*args*/)
    {
        m_textEntryGridOpened = false;
        UpdateMoreButton();
    }

    void ColorPicker::UpdateMoreButton()
    {
        if (auto&& moreButton = m_moreButton.get())
        {
            Automation::AutomationProperties::SetName(moreButton, colorpicker::resource(m_textEntryGridOpened ? L"AutomationNameMoreButtonExpanded" : L"AutomationNameMoreButtonCollapsed"));
        }

        if (auto&& moreButtonLabel = m_moreButtonLabel.get())
        {
            moreButtonLabel.Text(colorpicker::resource(m_textEntryGridOpened ? L"TextMoreButtonLabelExpanded" : L"TextMoreButtonLabelCollapsed"));
        }

        UpdateVisualState(true /* useTransitions */);
    }

    void ColorPicker::OnColorRepresentationComboBoxSelectionChanged(winrt::Windows::Foundation::IInspectable const& /*sender*/, Controls::SelectionChangedEventArgs const& /*args*/)
    {
        /* Update UIA Name for Hex TextBox */
        if (auto&& colorRepresentationComboBox = m_colorRepresentationComboBox.get())
        {
            if (auto&& hexTextBox = m_hexTextBox.get())
            {
                if (colorRepresentationComboBox.SelectedIndex() == 0)
                {
                    Automation::AutomationProperties::SetName(hexTextBox, colorpicker::resource(L"AutomationNameRGBHexTextBox"));
                }
                else
                {
                    Automation::AutomationProperties::SetName(hexTextBox, colorpicker::resource(L"AutomationNameHSVHexTextBox"));
                }
            }
        }

        UpdateVisualState(true /* useTransitions */);
    }

    void ColorPicker::OnTextBoxGotFocus(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& /*args*/)
    {
        Controls::TextBox textBox = sender.as<Controls::TextBox>();

        m_isFocusedTextBoxValid = true;
        m_previousString = textBox.Text();
    }

    void ColorPicker::OnTextBoxLostFocus(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& /*args*/)
    {
        Controls::TextBox textBox = sender.as<Controls::TextBox>();

        // When a text box loses focus, we want to check whether its contents were valid.
        // If they weren't, then we'll roll back its contents to their last valid value.
        if (!m_isFocusedTextBoxValid)
        {
            textBox.Text(m_previousString);
        }

        // Now that we know that no text box is currently being edited, we'll update all of the color controls
        // in order to clear away any invalid values currently in any text box.
        UpdateColorControls(ColorUpdateReason::ColorPropertyChanged);
    }

    void ColorPicker::OnRgbTextChanging(Controls::TextBox const& sender, Controls::TextBoxTextChangingEventArgs const& /*args*/)
    {
        // If we're in the process of updating controls in response to a color change,
        // then we don't want to do anything in response to a control being updated,
        // since otherwise we'll get into an infinite loop of updating.
        if (m_updatingControls)
        {
            return;
        }

        // We'll respond to the text change if the user has entered a valid value.
        // Otherwise, we'll do nothing except mark the text box's contents as invalid.
        auto componentValue = TryParseInt(sender.Text());
        if (!componentValue.has_value() || componentValue.value() > 255)
        {
            m_isFocusedTextBoxValid = false;
        }
        else
        {
            m_isFocusedTextBoxValid = true;
            UpdateColor(ApplyConstraintsToRgbColor(GetRgbColorFromTextBoxes()), ColorUpdateReason::RgbTextBoxChanged);
        }
    }

    void ColorPicker::OnHueTextChanging(Controls::TextBox const& /*sender*/, Controls::TextBoxTextChangingEventArgs const& /*args*/)
    {
        // If we're in the process of updating controls in response to a color change,
        // then we don't want to do anything in response to a control being updated,
        // since otherwise we'll get into an infinite loop of updating.
        if (m_updatingControls)
        {
            return;
        }

        // We'll respond to the text change if the user has entered a valid value.
        // Otherwise, we'll do nothing except mark the text box's contents as invalid.
        auto hueValue = TryParseInt(m_hueTextBox.get().Text());
        if (!hueValue.has_value() ||
            hueValue.value() < static_cast<unsigned long>(MinHue()) ||
            hueValue.value() > static_cast<unsigned long>(MaxHue()))
        {
            m_isFocusedTextBoxValid = false;
        }
        else
        {
            m_isFocusedTextBoxValid = true;
            UpdateColor(GetHsvColorFromTextBoxes(), ColorUpdateReason::HsvTextBoxChanged);
        }
    }

    void ColorPicker::OnSaturationTextChanging(Controls::TextBox const& /*sender*/, Controls::TextBoxTextChangingEventArgs const& /*args*/)
    {
        // If we're in the process of updating controls in response to a color change,
        // then we don't want to do anything in response to a control being updated,
        // since otherwise we'll get into an infinite loop of updating.
        if (m_updatingControls)
        {
            return;
        }

        // We'll respond to the text change if the user has entered a valid value.
        // Otherwise, we'll do nothing except mark the text box's contents as invalid.
        auto saturationValue = TryParseInt(m_saturationTextBox.get().Text());
        if (!saturationValue.has_value() ||
            saturationValue.value() < static_cast<unsigned long>(MinSaturation()) ||
            saturationValue.value() > static_cast<unsigned long>(MaxSaturation()))
        {
            m_isFocusedTextBoxValid = false;
        }
        else
        {
            m_isFocusedTextBoxValid = true;
            UpdateColor(GetHsvColorFromTextBoxes(), ColorUpdateReason::HsvTextBoxChanged);
        }
    }

    void ColorPicker::OnValueTextChanging(Controls::TextBox const& /*sender*/, Controls::TextBoxTextChangingEventArgs const& /*args*/)
    {
        // If we're in the process of updating controls in response to a color change,
        // then we don't want to do anything in response to a control being updated,
        // since otherwise we'll get into an infinite loop of updating.
        if (m_updatingControls)
        {
            return;
        }

        // We'll respond to the text change if the user has entered a valid value.
        // Otherwise, we'll do nothing except mark the text box's contents as invalid.
        auto value = TryParseInt(m_valueTextBox.get().Text());
        if (!value.has_value() ||
            value.value() < static_cast<unsigned long>(MinValue()) ||
            value.value() > static_cast<unsigned long>(MaxValue()))
        {
            m_isFocusedTextBoxValid = false;
        }
        else
        {
            m_isFocusedTextBoxValid = true;
            UpdateColor(GetHsvColorFromTextBoxes(), ColorUpdateReason::HsvTextBoxChanged);
        }
    }

    void ColorPicker::OnAlphaTextChanging(Controls::TextBox const& /*sender*/, Controls::TextBoxTextChangingEventArgs const& /*args*/)
    {
        // If we're in the process of updating controls in response to a color change,
        // then we don't want to do anything in response to a control being updated,
        // since otherwise we'll get into an infinite loop of updating.
        if (m_updatingControls)
        {
            return;
        }

        if (auto&& alphaTextBox = m_alphaTextBox.get())
        {
            // If the user hasn't entered a %, we'll do that for them, keeping the cursor
            // where it was before.
            int cursorPosition = alphaTextBox.SelectionStart() + alphaTextBox.SelectionLength();

            const auto text = alphaTextBox.Text();
            if (text.empty() || text.begin()[text.size() - 1] != '%')
            {
                ChangeGuard formatting(m_updatingControls);
                alphaTextBox.Text(static_cast<std::wstring>(text) + std::wstring(L"%"));
                alphaTextBox.SelectionStart(cursorPosition);
            }

            // We'll respond to the text change if the user has entered a valid value.
            // Otherwise, we'll do nothing except mark the text box's contents as invalid.
            winrt::hstring alphaString{ static_cast<std::wstring>(alphaTextBox.Text()).substr(0, alphaTextBox.Text().size() - 1) };
            auto alphaValue = TryParseInt(alphaString);
            if (!alphaValue.has_value() || alphaValue.value() > 100)
            {
                m_isFocusedTextBoxValid = false;
            }
            else
            {
                m_isFocusedTextBoxValid = true;
                UpdateColor(alphaValue.value() / 100.0, ColorUpdateReason::AlphaTextBoxChanged);
            }
        }
    }

    void ColorPicker::OnHexTextChanging(Controls::TextBox const& /*sender*/, Controls::TextBoxTextChangingEventArgs const& /*args*/)
    {
        // If we're in the process of updating controls in response to a color change,
        // then we don't want to do anything in response to a control being updated,
        // since otherwise we'll get into an infinite loop of updating.
        if (m_updatingControls)
        {
            return;
        }

        auto&& hexTextBox = m_hexTextBox.get();

        // If the user hasn't entered a #, we'll do that for them, keeping the cursor
        // where it was before.
        const auto text = hexTextBox.Text();
        if (text.empty() || text.begin()[0] != '#')
        {
            ChangeGuard formatting(m_updatingControls);
            hexTextBox.Text(std::wstring(L"#") + static_cast<std::wstring>(text));
            hexTextBox.SelectionStart(hexTextBox.Text().size());
        }

        // We'll respond to the text change if the user has entered a valid value.
        // Otherwise, we'll do nothing except mark the text box's contents as invalid.
        bool isAlphaEnabled = IsAlphaEnabled();
        auto [rgbValue, alphaValue] = [this, isAlphaEnabled]() {
            return isAlphaEnabled ?
                HexToRgba(m_hexTextBox.get().Text()) :
                std::make_tuple(HexToRgb(m_hexTextBox.get().Text()), 1.0);
        }();

        if (rgbValue.r < 0 || rgbValue.g < 0 || rgbValue.b < 0 || alphaValue < 0 || alphaValue > 1)
        {
            m_isFocusedTextBoxValid = false;
        }
        else
        {
            m_isFocusedTextBoxValid = true;
            UpdateColor(ApplyConstraintsToRgbColor(rgbValue), ColorUpdateReason::HexTextBoxChanged);
            UpdateColor(alphaValue, ColorUpdateReason::HexTextBoxChanged);
        }
    }

    Rgb ColorPicker::GetRgbColorFromTextBoxes()
    {
        auto read = [](auto const& box, double fallback) { return box ? _wtoi(box.Text().c_str()) / 255. : fallback; };
        return { read(m_redTextBox.get(), m_currentRgb.r), read(m_greenTextBox.get(), m_currentRgb.g), read(m_blueTextBox.get(), m_currentRgb.b) };
    }

    Hsv ColorPicker::GetHsvColorFromTextBoxes()
    {
        auto read = [](auto const& box, double fallback, double scale) { return box ? _wtoi(box.Text().c_str()) / scale : fallback; };
        return { read(m_hueTextBox.get(), m_currentHsv.h, 1.), read(m_saturationTextBox.get(), m_currentHsv.s, 100.), read(m_valueTextBox.get(), m_currentHsv.v, 100.) };
    }

    winrt::hstring ColorPicker::GetCurrentHexValue()
    {
        return IsAlphaEnabled() ? RgbaToHex(m_currentRgb, m_currentAlpha) : RgbToHex(m_currentRgb);
    }

    Rgb ColorPicker::ApplyConstraintsToRgbColor(const Rgb &rgb)
    {
        double minHue = MinHue();
        double maxHue = MaxHue();
        double minSaturation = MinSaturation() / 100.0;
        double maxSaturation = MaxSaturation() / 100.0;
        double minValue = MinValue() / 100.0;
        double maxValue = MaxValue() / 100.0;

        Hsv hsv = RgbToHsv(rgb);

        hsv.h = std::max(minHue, std::min(hsv.h, maxHue));
        hsv.s = std::max(minSaturation, std::min(hsv.s, maxSaturation));
        hsv.v = std::max(minValue, std::min(hsv.v, maxValue));

        return HsvToRgb(hsv);
    }

    void ColorPicker::UpdateThirdDimensionSlider()
    {
        if (!m_thirdDimensionSlider.get() || !m_thirdDimensionSliderGradientBrush.get())
        {
            return;
        }

        ChangeGuard updatingControls(m_updatingControls);
        auto&& thirdDimensionSlider = m_thirdDimensionSlider.get();
        auto&& thirdDimensionSliderGradientBrush = m_thirdDimensionSliderGradientBrush.get();

        // Since the slider changes only one color dimension, we can use a LinearGradientBrush
        // for its background instead of needing to manually set pixels ourselves.
        // We'll have the gradient go between the minimum and maximum values in the case where
        // the slider handles saturation or value, or in the case where it handles hue,
        // we'll have it go between red, yellow, green, cyan, blue, and purple, in that order.
        thirdDimensionSliderGradientBrush.GradientStops().Clear();

        switch (ColorSpectrumComponents())
        {
        case Controls::ColorSpectrumComponents::HueValue:
        case Controls::ColorSpectrumComponents::ValueHue:
        {
            int minSaturation = MinSaturation();
            int maxSaturation = MaxSaturation();

            thirdDimensionSlider.Minimum(minSaturation);
            thirdDimensionSlider.Maximum(std::max(minSaturation, maxSaturation));
            thirdDimensionSlider.Value(m_currentHsv.s * 100);

            // If MinSaturation >= MaxSaturation, then by convention MinSaturation is the only value
            // that the slider can take.
            if (minSaturation >= maxSaturation)
            {
                maxSaturation = minSaturation;
            }

            AddGradientStop(thirdDimensionSliderGradientBrush, 0.0, { m_currentHsv.h, minSaturation / 100.0, 1.0 }, 1.0);
            AddGradientStop(thirdDimensionSliderGradientBrush, 1.0, { m_currentHsv.h, maxSaturation / 100.0, 1.0 }, 1.0);
        }
        break;

        case Controls::ColorSpectrumComponents::HueSaturation:
        case Controls::ColorSpectrumComponents::SaturationHue:
        {
            int minValue = MinValue();
            int maxValue = MaxValue();

            thirdDimensionSlider.Minimum(minValue);
            thirdDimensionSlider.Maximum(std::max(minValue, maxValue));
            thirdDimensionSlider.Value(m_currentHsv.v * 100);

            // If MinValue >= MaxValue, then by convention MinValue is the only value
            // that the slider can take.
            if (minValue >= maxValue)
            {
                maxValue = minValue;
            }

            AddGradientStop(thirdDimensionSliderGradientBrush, 0.0, { m_currentHsv.h, m_currentHsv.s, minValue / 100.0 }, 1.0);
            AddGradientStop(thirdDimensionSliderGradientBrush, 1.0, { m_currentHsv.h, m_currentHsv.s, maxValue / 100.0 }, 1.0);
        }
        break;

        case Controls::ColorSpectrumComponents::ValueSaturation:
        case Controls::ColorSpectrumComponents::SaturationValue:
        {
            int minHue = MinHue();
            int maxHue = MaxHue();

            thirdDimensionSlider.Minimum(minHue);
            thirdDimensionSlider.Maximum(std::max(minHue, maxHue));
            thirdDimensionSlider.Value(m_currentHsv.h);

            // If MinHue >= MaxHue, then by convention MinHue is the only value
            // that the slider can take.
            if (minHue >= maxHue)
            {
                maxHue = minHue;
            }

            double minOffset = minHue / 359.0;
            double maxOffset = maxHue / 359.0;

            // With unclamped hue values, we have six different gradient stops, corresponding to red, yellow, green, cyan, blue, and purple.
            // However, with clamped hue values, we may not need all of those gradient stops.
            // We know we need a gradient stop at the start and end corresponding to the min and max values for hue,
            // and then in the middle, we'll add any gradient stops corresponding to the hue of those six pure colors that exist
            // between the min and max hue.
            AddGradientStop(thirdDimensionSliderGradientBrush, 0.0, { static_cast<double>(minHue), 1.0, 1.0 }, 1.0);

            for (int sextant = 1; sextant <= 5; sextant++)
            {
                double offset = sextant / 6.0;

                if (minOffset < offset && maxOffset > offset)
                {
                    AddGradientStop(thirdDimensionSliderGradientBrush, (offset - minOffset) / (maxOffset - minOffset), { 60.0 * sextant, 1.0, 1.0 }, 1.0);
                }
            }

            AddGradientStop(thirdDimensionSliderGradientBrush, 1.0, { static_cast<double>(maxHue), 1.0, 1.0 }, 1.0);
        }
        break;
        }
    }

    void ColorPicker::SetThirdDimensionSliderChannel()
    {
        if (auto&& thirdDimensionSlider = m_thirdDimensionSlider.get())
        {
            switch (ColorSpectrumComponents())
            {
            case Controls::ColorSpectrumComponents::ValueSaturation:
            case Controls::ColorSpectrumComponents::SaturationValue:
                thirdDimensionSlider.ColorChannel(Controls::ColorPickerHsvChannel::Hue);
                Automation::AutomationProperties::SetName(thirdDimensionSlider, colorpicker::resource(L"AutomationNameHueSlider"));
                break;

            case Controls::ColorSpectrumComponents::HueValue:
            case Controls::ColorSpectrumComponents::ValueHue:
                thirdDimensionSlider.ColorChannel(Controls::ColorPickerHsvChannel::Saturation);
                Automation::AutomationProperties::SetName(thirdDimensionSlider, colorpicker::resource(L"AutomationNameSaturationSlider"));
                break;

            case Controls::ColorSpectrumComponents::HueSaturation:
            case Controls::ColorSpectrumComponents::SaturationHue:
                thirdDimensionSlider.ColorChannel(Controls::ColorPickerHsvChannel::Value);
                Automation::AutomationProperties::SetName(thirdDimensionSlider, colorpicker::resource(L"AutomationNameValueSlider"));
                break;
            }
        }
    }

    void ColorPicker::UpdateAlphaSlider()
    {
        if (!m_alphaSlider.get() || !m_alphaSliderGradientBrush.get())
        {
            return;
        }

        auto&& alphaSlider = m_alphaSlider.get();
        auto&& alphaSliderGradientBrush = m_alphaSliderGradientBrush.get();

        // Since the slider changes only one color dimension, we can use a LinearGradientBrush
        // for its background instead of needing to manually set pixels ourselves.
        // We'll have the gradient go between the minimum and maximum values in the case where
        // the slider handles saturation or value, or in the case where it handles hue,
        // we'll have it go between red, yellow, green, cyan, blue, and purple, in that order.
        alphaSliderGradientBrush.GradientStops().Clear();

        alphaSlider.Minimum(0);
        alphaSlider.Maximum(100);
        alphaSlider.Value(m_currentAlpha * 100);

        AddGradientStop(alphaSliderGradientBrush, 0.0, m_currentHsv, 0.0);
        AddGradientStop(alphaSliderGradientBrush, 1.0, m_currentHsv, 1.0);
    }

    void ColorPicker::AddGradientStop(const Media::LinearGradientBrush& brush, double offset, Hsv hsvColor, double alpha)
    {
        Media::GradientStop stop;

        Rgb rgbColor = HsvToRgb(hsvColor);

        stop.Color(winrt::Windows::UI::ColorHelper::FromArgb(
            static_cast<unsigned char>(round(alpha * 255)),
            static_cast<unsigned char>(round(rgbColor.r * 255)),
            static_cast<unsigned char>(round(rgbColor.g * 255)),
            static_cast<unsigned char>(round(rgbColor.b * 255))));
        stop.Offset(offset);

        brush.GradientStops().Append(stop);
    }
}
