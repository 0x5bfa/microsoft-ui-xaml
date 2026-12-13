// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ColorPicker/ColorPicker.mux.h"
#include <winrt/Windows.System.Threading.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace colorpicker;

    // Unpackaged hosts can apply the control before the theme dictionary
    // is available. Keep the same named parts and event wiring in both paths.
    ColorPicker::Visual ColorPicker::default_content()
    {
        using GridPart = Controls::Grid;
        GridPart root;
        root.Name(L"RootGrid");
        root.Padding({ 0, 4, 0, 4 });
        auto row = [](GridPart const& grid, bool automatic)
        {
            Controls::RowDefinition item;
            item.Height({ 1, automatic ? Xaml::GridUnitType::Auto : Xaml::GridUnitType::Star });
            grid.RowDefinitions().Append(item);
        };
        auto column = [](GridPart const& grid, bool automatic)
        {
            Controls::ColumnDefinition item;
            item.Width({ 1, automatic ? Xaml::GridUnitType::Auto : Xaml::GridUnitType::Star });
            grid.ColumnDefinitions().Append(item);
        };
        for (int i = 0; i < 4; ++i)
        {
            row(root, true);
            column(root, i != 0);
        }

        GridPart spectrumGrid;
        spectrumGrid.Name(L"ColorSpectrumGrid");
        column(spectrumGrid, false);
        column(spectrumGrid, true);
        Primitives::ColorSpectrum spectrum;
        spectrum.Name(L"ColorSpectrum");
        spectrum.MinWidth(256);
        spectrum.MinHeight(256);
        spectrum.MaxWidth(336);
        spectrum.MaxHeight(336);
        spectrum.TabIndex(0);
        spectrumGrid.Children().Append(spectrum);

        GridPart preview;
        preview.Name(L"ColorPreviewRectangleGrid");
        for (int i = 0; i < 2; ++i)
        {
            row(preview, false);
            column(preview, false);
        }
        for (auto name : { L"ColorPreviewChecker", L"ColorPreviewRectangle", L"PreviousColorRectangle", L"BorderRectangle" })
        {
            Shapes::Rectangle part;
            part.Name(name);
            part.RadiusX(CornerRadius().TopLeft);
            part.RadiusY(CornerRadius().BottomRight);
            GridPart::SetColumnSpan(part, 2);
            GridPart::SetRowSpan(part, 2);
            if (std::wstring_view(name) == L"ColorPreviewChecker") part.Fill(Media::ImageBrush{});
            if (std::wstring_view(name) == L"BorderRectangle")
            {
                part.Stroke(Media::SolidColorBrush({ 48, 0, 0, 0 }));
                part.StrokeThickness(2);
                part.IsHitTestVisible(false);
            }
            preview.Children().Append(part);
        }
        spectrumGrid.Children().Append(preview);
        root.Children().Append(spectrumGrid);

        for (bool alpha : { false, true })
        {
            GridPart grid;
            grid.Name(alpha ? L"AlphaSliderGrid" : L"ThirdDimensionSliderGrid");
            if (alpha)
            {
                Shapes::Rectangle checkerPart;
                checkerPart.Name(L"AlphaSliderCheckeredBackgroundRectangle");
                checkerPart.Fill(Media::ImageBrush{});
                checkerPart.RadiusX(6);
                checkerPart.RadiusY(6);
                grid.Children().Append(checkerPart);
            }
            Shapes::Rectangle track;
            track.Name(alpha ? L"AlphaSliderBackgroundRectangle" : L"ThirdDimensionBackgroundRectangle");
            track.Fill(Media::LinearGradientBrush{});
            track.RadiusX(6);
            track.RadiusY(6);
            grid.Children().Append(track);
            Primitives::ColorPickerSlider slider;
            slider.Name(alpha ? L"AlphaSlider" : L"ThirdDimensionSlider");
            slider.IsThumbToolTipEnabled(false);
            slider.TabIndex(alpha ? 2 : 1);
            grid.Children().Append(slider);
            root.Children().Append(grid);
        }

        Controls::StackPanel entries;
        entries.Name(L"MoreEntriesPanel");
        Primitives::ToggleButton more;
        more.Name(L"MoreButton");
        Controls::StackPanel content;
        content.Orientation(Controls::Orientation::Horizontal);
        Controls::TextBlock label;
        label.Name(L"MoreButtonLabel");
        content.Children().Append(label);
        Controls::FontIcon icon;
        icon.Name(L"MoreGlyph");
        icon.FontSize(12);
        icon.Margin({ 8, 0, 0, 0 });
        content.Children().Append(icon);
        more.Content(content);
        more.TabIndex(3);
        entries.Children().Append(more);

        GridPart text;
        text.Name(L"TextEntryGrid");
        for (int i = 0; i < 3; ++i)
        {
            row(text, true);
            column(text, i != 1);
        }
        Controls::ComboBox mode;
        mode.Name(L"ColorRepresentationComboBox");
        mode.Width(120);
        mode.TabIndex(4);
        for (auto name : { L"RGBComboBoxItem", L"HSVComboBoxItem" })
        {
            Controls::ComboBoxItem item;
            item.Name(name);
            mode.Items().Append(item);
        }
        mode.SelectedIndex(0);
        text.Children().Append(mode);

        Controls::StackPanel panels;
        panels.Name(L"ColorTextInputPanels");
        GridPart::SetColumnSpan(panels, 3);
        Controls::StackPanel channels;
        channels.Name(L"ColorChannelTextInputPanel");
        panels.Children().Append(channels);
        auto makeGroup = [&](hstring const& name, std::initializer_list<hstring> names)
        {
            GridPart group;
            group.Name(name);
            column(group, true);
            column(group, false);
            int index{};
            for (auto const& channel : names)
            {
                row(group, true);
                Controls::TextBox box;
                box.Name(channel + L"TextBox");
                box.Width(120);
                box.MaxLength(channel == L"Alpha" ? 4 : 3);
                box.Margin({ 0, 12, 0, 0 });
                GridPart::SetRow(box, index);
                group.Children().Append(box);
                Controls::TextBlock title;
                title.Name(channel + L"Label");
                title.VerticalAlignment(Xaml::VerticalAlignment::Center);
                title.Margin({ 8, 12, 0, 0 });
                GridPart::SetRow(title, index++);
                GridPart::SetColumn(title, 1);
                group.Children().Append(title);
            }
            return group;
        };
        channels.Children().Append(makeGroup(L"RgbPanel", { L"Red", L"Green", L"Blue" }));
        channels.Children().Append(makeGroup(L"HsvPanel", { L"Hue", L"Saturation", L"Value" }));
        panels.Children().Append(makeGroup(L"AlphaPanel", { L"Alpha" }));
        text.Children().Append(panels);
        Controls::TextBox hex;
        hex.Name(L"HexTextBox");
        hex.MaxLength(IsAlphaEnabled() ? 9 : 7);
        text.Children().Append(hex);
        entries.Children().Append(text);
        root.Children().Append(entries);
        return root;
    }

    void ColorPicker::update_default_parts()
    {
        using GridPart = Controls::Grid;
        auto part = [&](hstring const& name) { return GetTemplateChild(name).try_as<Element>(); };
        auto show = [&](hstring const& name, bool visible)
        {
            if (auto child = part(name))
                child.Visibility(visible ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        };
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        bool spectrum = IsColorSpectrumVisible();
        bool previous = !!PreviousColor();
        bool alpha = IsAlphaEnabled();
        bool button = vertical && IsMoreButtonVisible();
        bool rgb = !m_colorRepresentationComboBox.get() || m_colorRepresentationComboBox.get().SelectedIndex() == 0;
        show(L"ColorSpectrum", spectrum);
        show(L"ColorPreviewRectangleGrid", IsColorPreviewVisible());
        show(L"PreviousColorRectangle", previous);
        show(L"ThirdDimensionSliderGrid", IsColorSliderVisible());
        show(L"AlphaSliderGrid", alpha && IsAlphaSliderVisible());
        show(L"MoreButton", button);
        show(L"TextEntryGrid", !button || m_textEntryGridOpened);
        show(L"ColorRepresentationComboBox", IsColorChannelTextInputVisible());
        show(L"ColorChannelTextInputPanel", IsColorChannelTextInputVisible());
        show(L"RgbPanel", rgb);
        show(L"HsvPanel", !rgb);
        show(L"AlphaPanel", alpha && IsAlphaTextInputVisible());
        show(L"HexTextBox", IsHexInputVisible());

        if (auto root = part(L"RootGrid"))
        {
            root.MinWidth(vertical ? 312 : 0);
            root.MaxWidth(vertical ? 392 : 10000);
            root.MinHeight(vertical ? 0 : 312);
            root.MaxHeight(vertical ? INFINITY : 392);
        }
        if (auto grid = part(L"ColorSpectrumGrid")) grid.Margin({ 0, 0, 0, vertical ? 16. : 0. });
        if (auto preview = m_colorPreviewRectangleGrid.get())
        {
            preview.Width(spectrum ? 44 : NAN);
            preview.Height(spectrum ? NAN : 44);
            preview.Margin({ spectrum ? 12. : 0., 0, 0, 0 });
            GridPart::SetColumn(preview, spectrum ? 1 : 0);
            GridPart::SetColumnSpan(preview, spectrum ? 1 : 2);
        }
        if (auto current = m_colorPreviewRectangle.get())
        {
            GridPart::SetRowSpan(current, previous && spectrum ? 1 : 2);
            GridPart::SetColumnSpan(current, previous && !spectrum ? 1 : 2);
        }
        if (auto old = m_previousColorRectangle.get())
        {
            GridPart::SetRow(old, spectrum ? 1 : 0);
            GridPart::SetColumn(old, spectrum ? 0 : 1);
            GridPart::SetColumnSpan(old, spectrum ? 2 : 1);
            GridPart::SetRowSpan(old, spectrum ? 1 : 2);
        }

        int index{};
        for (auto name : { L"ThirdDimensionSliderGrid", L"AlphaSliderGrid", L"MoreEntriesPanel" })
        {
            ++index;
            if (auto panel = part(name))
            {
                GridPart::SetRow(panel, vertical ? index : 0);
                GridPart::SetColumn(panel, vertical ? 0 : index);
                double margin = index == 1 ? 6. : index == 2 ? 16. : 0.;
                panel.Margin({ 0, 0, vertical ? 0. : margin, vertical ? margin : 0. });
            }
        }
        for (auto slider : { m_thirdDimensionSlider.get(), m_alphaSlider.get() })
            if (slider) slider.Orientation(vertical ? Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
        for (auto name : { L"ThirdDimensionBackgroundRectangle", L"AlphaSliderCheckeredBackgroundRectangle", L"AlphaSliderBackgroundRectangle" })
        {
            if (auto track = part(name).try_as<Shapes::Rectangle>())
            {
                track.Width(vertical ? NAN : 12);
                track.Height(vertical ? 12 : NAN);
                track.HorizontalAlignment(vertical ? Xaml::HorizontalAlignment::Stretch : Xaml::HorizontalAlignment::Center);
                track.VerticalAlignment(vertical ? Xaml::VerticalAlignment::Center : Xaml::VerticalAlignment::Stretch);
                if (auto gradient = track.Fill().try_as<Media::LinearGradientBrush>())
                {
                    gradient.StartPoint({ 0, vertical ? 0.f : 1.f });
                    gradient.EndPoint({ vertical ? 1.f : 0.f, 0 });
                }
            }
        }
        if (auto glyph = part(L"MoreGlyph").try_as<Controls::FontIcon>())
            glyph.Glyph(m_textEntryGridOpened ? L"\xE70E" : L"\xE70D");
        if (auto combo = m_colorRepresentationComboBox.get()) GridPart::SetRow(combo, vertical ? 0 : 1);
        if (auto panels = part(L"ColorTextInputPanels")) GridPart::SetRow(panels, vertical ? 1 : 2);
        if (auto hex = m_hexTextBox.get())
        {
            bool right = vertical && IsColorChannelTextInputVisible();
            GridPart::SetColumn(hex, right ? 2 : 0);
            GridPart::SetColumnSpan(hex, vertical ? 1 : 3);
            hex.HorizontalAlignment(right ? Xaml::HorizontalAlignment::Right : Xaml::HorizontalAlignment::Left);
            hex.Width(vertical ? 132 : 120);
            hex.Margin({ 0, 0, 0, vertical ? 0. : 12. });
        }
    }

    void ColorPicker::OnApplyTemplate()
    {
        disconnect();

        m_colorSpectrum.set(GetTemplateChild(L"ColorSpectrum").try_as<Controls::Primitives::ColorSpectrum>());

        m_colorPreviewRectangleGrid.set(GetTemplateChild(L"ColorPreviewRectangleGrid").try_as<Controls::Grid>());
        m_colorPreviewRectangle.set(GetTemplateChild(L"ColorPreviewRectangle").try_as<Shapes::Rectangle>());
        m_previousColorRectangle.set(GetTemplateChild(L"PreviousColorRectangle").try_as<Shapes::Rectangle>());
        m_colorPreviewRectangleCheckeredBackgroundImageBrush.set(GetTemplateChild(L"ColorPreviewRectangleCheckeredBackgroundImageBrush").try_as<Media::ImageBrush>());

        m_thirdDimensionSlider.set(GetTemplateChild(L"ThirdDimensionSlider").try_as<Controls::Primitives::ColorPickerSlider>());
        m_thirdDimensionSliderGradientBrush.set(GetTemplateChild(L"ThirdDimensionSliderGradientBrush").try_as<Media::LinearGradientBrush>());

        m_alphaSlider.set(GetTemplateChild(L"AlphaSlider").try_as<Controls::Primitives::ColorPickerSlider>());
        m_alphaSliderGradientBrush.set(GetTemplateChild(L"AlphaSliderGradientBrush").try_as<Media::LinearGradientBrush>());
        m_alphaSliderBackgroundRectangle.set(GetTemplateChild(L"AlphaSliderBackgroundRectangle").try_as<Shapes::Rectangle>());
        m_alphaSliderCheckeredBackgroundImageBrush.set(GetTemplateChild(L"AlphaSliderCheckeredBackgroundImageBrush").try_as<Media::ImageBrush>());

        m_moreButton.set(GetTemplateChild(L"MoreButton").try_as<Controls::Primitives::ButtonBase>());

        m_colorRepresentationComboBox.set(GetTemplateChild(L"ColorRepresentationComboBox").try_as<Controls::ComboBox>());

        m_redTextBox.set(GetTemplateChild(L"RedTextBox").try_as<Controls::TextBox>());
        m_greenTextBox.set(GetTemplateChild(L"GreenTextBox").try_as<Controls::TextBox>());
        m_blueTextBox.set(GetTemplateChild(L"BlueTextBox").try_as<Controls::TextBox>());
        m_hueTextBox.set(GetTemplateChild(L"HueTextBox").try_as<Controls::TextBox>());
        m_saturationTextBox.set(GetTemplateChild(L"SaturationTextBox").try_as<Controls::TextBox>());
        m_valueTextBox.set(GetTemplateChild(L"ValueTextBox").try_as<Controls::TextBox>());
        m_alphaTextBox.set(GetTemplateChild(L"AlphaTextBox").try_as<Controls::TextBox>());
        m_hexTextBox.set(GetTemplateChild(L"HexTextBox").try_as<Controls::TextBox>());

        m_RgbComboBoxItem.set(GetTemplateChild(L"RGBComboBoxItem").try_as<Controls::ComboBoxItem>());
        m_HsvComboBoxItem.set(GetTemplateChild(L"HSVComboBoxItem").try_as<Controls::ComboBoxItem>());
        m_redLabel.set(GetTemplateChild(L"RedLabel").try_as<Controls::TextBlock>());
        m_greenLabel.set(GetTemplateChild(L"GreenLabel").try_as<Controls::TextBlock>());
        m_blueLabel.set(GetTemplateChild(L"BlueLabel").try_as<Controls::TextBlock>());
        m_hueLabel.set(GetTemplateChild(L"HueLabel").try_as<Controls::TextBlock>());
        m_saturationLabel.set(GetTemplateChild(L"SaturationLabel").try_as<Controls::TextBlock>());
        m_valueLabel.set(GetTemplateChild(L"ValueLabel").try_as<Controls::TextBlock>());
        m_alphaLabel.set(GetTemplateChild(L"AlphaLabel").try_as<Controls::TextBlock>());

        m_checkerColorBrush.set(GetTemplateChild(L"CheckerColorBrush").try_as<Media::SolidColorBrush>());

        if (!Template())
        {
            sync_spectrum();
            if (auto part = GetTemplateChild(L"ThirdDimensionBackgroundRectangle").try_as<Shapes::Rectangle>())
                m_thirdDimensionSliderGradientBrush.set(part.Fill().try_as<Media::LinearGradientBrush>());
            if (auto part = m_alphaSliderBackgroundRectangle.get())
                m_alphaSliderGradientBrush.set(part.Fill().try_as<Media::LinearGradientBrush>());
            if (auto part = GetTemplateChild(L"AlphaSliderCheckeredBackgroundRectangle").try_as<Shapes::Rectangle>())
                m_alphaSliderCheckeredBackgroundImageBrush.set(part.Fill().try_as<Media::ImageBrush>());
            if (auto part = GetTemplateChild(L"ColorPreviewChecker").try_as<Shapes::Rectangle>())
                m_colorPreviewRectangleCheckeredBackgroundImageBrush.set(part.Fill().try_as<Media::ImageBrush>());
            if (auto combo = m_colorRepresentationComboBox.get(); combo && combo.Items().Size() == 2)
            {
                m_RgbComboBoxItem.set(combo.Items().GetAt(0).try_as<Controls::ComboBoxItem>());
                m_HsvComboBoxItem.set(combo.Items().GetAt(1).try_as<Controls::ComboBoxItem>());
            }
        }

        if (auto&& colorSpectrum = m_colorSpectrum.get())
        {
            handlers.colorSpectrumColorChanged = colorSpectrum.ColorChanged(auto_revoke, { get_weak(), &ColorPicker::OnColorSpectrumColorChanged });
            handlers.colorSpectrumSizeChanged = colorSpectrum.SizeChanged(auto_revoke, { get_weak(), &ColorPicker::OnColorSpectrumSizeChanged });

            Automation::AutomationProperties::SetName(colorSpectrum, colorpicker::resource(L"AutomationNameColorSpectrum"));
        }

        if (auto&& colorPreviewRectangleGrid = m_colorPreviewRectangleGrid.get())
        {
            handlers.colorPreviewRectangleGridSizeChanged = colorPreviewRectangleGrid.SizeChanged(auto_revoke, { get_weak(), &ColorPicker::OnColorPreviewRectangleGridSizeChanged });
        }

        if (auto&& thirdDimensionSlider = m_thirdDimensionSlider.get())
        {
            handlers.thirdDimensionSliderValueChanged = thirdDimensionSlider.ValueChanged(auto_revoke, { get_weak(), &ColorPicker::OnThirdDimensionSliderValueChanged });
            SetThirdDimensionSliderChannel();
        }

        if (auto&& alphaSlider = m_alphaSlider.get())
        {
            handlers.alphaSliderValueChanged = alphaSlider.ValueChanged(auto_revoke, { get_weak(), &ColorPicker::OnAlphaSliderValueChanged });
            alphaSlider.ColorChannel(Controls::ColorPickerHsvChannel::Alpha);

            Automation::AutomationProperties::SetName(alphaSlider, colorpicker::resource(L"AutomationNameAlphaSlider"));
        }

        if (auto&& alphaSliderBackgroundRectangle = m_alphaSliderBackgroundRectangle.get())
        {
            handlers.alphaSliderBackgroundRectangleSizeChanged = alphaSliderBackgroundRectangle.SizeChanged(auto_revoke, { get_weak(), &ColorPicker::OnAlphaSliderBackgroundRectangleSizeChanged });
        }

        if (auto&& moreButton = m_moreButton.get())
        {
            if (const auto moreButtonAsToggleButton = moreButton.try_as<Controls::Primitives::ToggleButton>())
            {
                handlers.moreButtonAsToggleButtonChecked = moreButtonAsToggleButton.Checked(auto_revoke, { get_weak(), &ColorPicker::OnMoreButtonChecked });
                handlers.moreButtonAsToggleButtonUnchecked = moreButtonAsToggleButton.Unchecked(auto_revoke, { get_weak(), &ColorPicker::OnMoreButtonUnchecked });
            }
            else
            {
                handlers.moreButtonClick = moreButton.Click(auto_revoke, { get_weak(), &ColorPicker::OnMoreButtonClicked });
            }

            Automation::AutomationProperties::SetName(moreButton, colorpicker::resource(L"AutomationNameMoreButtonCollapsed"));
            Automation::AutomationProperties::SetHelpText(moreButton, colorpicker::resource(L"HelpTextMoreButton"));

            if (const auto moreButtonLabel = GetTemplateChild(L"MoreButtonLabel").try_as<Controls::TextBlock>())
            {
                m_moreButtonLabel.set(moreButtonLabel);
                moreButtonLabel.Text(colorpicker::resource(L"TextMoreButtonLabelCollapsed"));
            }
        }

        if (auto&& colorRepresentationComboBox = m_colorRepresentationComboBox.get())
        {
            handlers.colorRepresentationComboBoxSelectionChanged = colorRepresentationComboBox.SelectionChanged(auto_revoke, { get_weak(), &ColorPicker::OnColorRepresentationComboBoxSelectionChanged });

            Automation::AutomationProperties::SetName(colorRepresentationComboBox, colorpicker::resource(L"AutomationNameColorModelComboBox"));
        }

        if (auto&& redTextBox = m_redTextBox.get())
        {
            handlers.redTextBoxTextChanging = redTextBox.TextChanging(auto_revoke, { get_weak(), &ColorPicker::OnRgbTextChanging });
            handlers.redTextBoxGotFocus = redTextBox.GotFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxGotFocus });
            handlers.redTextBoxLostFocus = redTextBox.LostFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxLostFocus });

            Automation::AutomationProperties::SetName(redTextBox, colorpicker::resource(L"AutomationNameRedTextBox"));
        }

        if (auto&& greenTextBox = m_greenTextBox.get())
        {
            handlers.greenTextBoxTextChanging = greenTextBox.TextChanging(auto_revoke, { get_weak(), &ColorPicker::OnRgbTextChanging });
            handlers.greenTextBoxGotFocus = greenTextBox.GotFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxGotFocus });
            handlers.greenTextBoxLostFocus = greenTextBox.LostFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxLostFocus });

            Automation::AutomationProperties::SetName(greenTextBox, colorpicker::resource(L"AutomationNameGreenTextBox"));
        }

        if (auto&& blueTextBox = m_blueTextBox.get())
        {
            handlers.blueTextBoxTextChanging = blueTextBox.TextChanging(auto_revoke, { get_weak(), &ColorPicker::OnRgbTextChanging });
            handlers.blueTextBoxGotFocus = blueTextBox.GotFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxGotFocus });
            handlers.blueTextBoxLostFocus = blueTextBox.LostFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxLostFocus });

            Automation::AutomationProperties::SetName(blueTextBox, colorpicker::resource(L"AutomationNameBlueTextBox"));
        }

        if (auto&& hueTextBox = m_hueTextBox.get())
        {
            handlers.hueTextBoxTextChanging = hueTextBox.TextChanging(auto_revoke, { get_weak(), &ColorPicker::OnHueTextChanging });
            handlers.hueTextBoxGotFocus = hueTextBox.GotFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxGotFocus });
            handlers.hueTextBoxLostFocus = hueTextBox.LostFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxLostFocus });

            Automation::AutomationProperties::SetName(hueTextBox, colorpicker::resource(L"AutomationNameHueTextBox"));
        }

        if (auto&& saturationTextBox = m_saturationTextBox.get())
        {
            handlers.saturationTextBoxTextChanging = saturationTextBox.TextChanging(auto_revoke, { get_weak(), &ColorPicker::OnSaturationTextChanging });
            handlers.saturationTextBoxGotFocus = saturationTextBox.GotFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxGotFocus });
            handlers.saturationTextBoxLostFocus = saturationTextBox.LostFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxLostFocus });

            Automation::AutomationProperties::SetName(saturationTextBox, colorpicker::resource(L"AutomationNameSaturationTextBox"));
        }

        if (auto&& valueTextBox = m_valueTextBox.get())
        {
            handlers.valueTextBoxTextChanging = valueTextBox.TextChanging(auto_revoke, { get_weak(), &ColorPicker::OnValueTextChanging });
            handlers.valueTextBoxGotFocus = valueTextBox.GotFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxGotFocus });
            handlers.valueTextBoxLostFocus = valueTextBox.LostFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxLostFocus });

            Automation::AutomationProperties::SetName(valueTextBox, colorpicker::resource(L"AutomationNameValueTextBox"));
        }

        if (auto&& alphaTextBox = m_alphaTextBox.get())
        {
            handlers.alphaTextBoxTextChanging = alphaTextBox.TextChanging(auto_revoke, { get_weak(), &ColorPicker::OnAlphaTextChanging });
            handlers.alphaTextBoxGotFocus = alphaTextBox.GotFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxGotFocus });
            handlers.alphaTextBoxLostFocus = alphaTextBox.LostFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxLostFocus });

            Automation::AutomationProperties::SetName(alphaTextBox, colorpicker::resource(L"AutomationNameAlphaTextBox"));
        }

        if (auto&& hexTextBox = m_hexTextBox.get())
        {
            handlers.hexTextBoxTextChanging = hexTextBox.TextChanging(auto_revoke, { get_weak(), &ColorPicker::OnHexTextChanging });
            handlers.hexTextBoxGotFocus = hexTextBox.GotFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxGotFocus });
            handlers.hexTextBoxLostFocus = hexTextBox.LostFocus(auto_revoke, { get_weak(), &ColorPicker::OnTextBoxLostFocus });

            Automation::AutomationProperties::SetName(hexTextBox, colorpicker::resource(L"AutomationNameRGBHexTextBox"));
        }

        if (auto&& rgbComboBoxItem = m_RgbComboBoxItem.get())
        {
            rgbComboBoxItem.Content(box_value(colorpicker::resource(L"ContentRGBComboBoxItem")));
        }

        if (auto&& hsvComboBoxItem = m_HsvComboBoxItem.get())
        {
            hsvComboBoxItem.Content(box_value(colorpicker::resource(L"ContentHSVComboBoxItem")));
        }

        if (auto&& redLabel = m_redLabel.get())
        {
            redLabel.Text(colorpicker::resource(L"TextRedLabel"));
        }

        if (auto&& greenLabel = m_greenLabel.get())
        {
            greenLabel.Text(colorpicker::resource(L"TextGreenLabel"));
        }

        if (auto&& blueLabel = m_blueLabel.get())
        {
            blueLabel.Text(colorpicker::resource(L"TextBlueLabel"));
        }

        if (auto&& hueLabel = m_hueLabel.get())
        {
            hueLabel.Text(colorpicker::resource(L"TextHueLabel"));
        }

        if (auto&& saturationLabel = m_saturationLabel.get())
        {
            saturationLabel.Text(colorpicker::resource(L"TextSaturationLabel"));
        }

        if (auto&& valueLabel = m_valueLabel.get())
        {
            valueLabel.Text(colorpicker::resource(L"TextValueLabel"));
        }

        if (auto&& alphaLabel = m_alphaLabel.get())
        {
            alphaLabel.Text(colorpicker::resource(L"TextAlphaLabel"));
        }

        if (auto&& checkerColorBrush = m_checkerColorBrush.get())
        {
            checkerToken = checkerColorBrush.RegisterPropertyChangedCallback(Media::SolidColorBrush::ColorProperty(), { get_weak(), &ColorPicker::OnCheckerColorChanged });
        }

        if (auto button = m_moreButton.get().try_as<Primitives::ToggleButton>())
            m_textEntryGridOpened = button.IsChecked() && button.IsChecked().Value();
        UpdateMoreButton();
        CreateColorPreviewCheckeredBackground();
        CreateAlphaSliderCheckeredBackground();
        UpdateVisualState(false /* useTransitions */);
        InitializeColor();
        UpdatePreviousColorRectangle();
    }

    void ColorPicker::disconnect()
    {
        handlers = {};
        if (auto brush = m_checkerColorBrush.get(); brush && checkerToken)
            brush.UnregisterPropertyChangedCallback(Media::SolidColorBrush::ColorProperty(), checkerToken);
        checkerToken = 0;
        for (size_t i = 0; i < 2; ++i)
        {
            ++revisions[i];
            if (tasks[i]) tasks[i].Cancel();
            tasks[i] = nullptr;
        }
        m_colorSpectrum.set(nullptr);
        m_colorPreviewRectangleGrid.set(nullptr);
        m_colorPreviewRectangle.set(nullptr);
        m_previousColorRectangle.set(nullptr);
        m_colorPreviewRectangleCheckeredBackgroundImageBrush.set(nullptr);
        m_thirdDimensionSlider.set(nullptr);
        m_thirdDimensionSliderGradientBrush.set(nullptr);
        m_alphaSlider.set(nullptr);
        m_alphaSliderGradientBrush.set(nullptr);
        m_alphaSliderBackgroundRectangle.set(nullptr);
        m_alphaSliderCheckeredBackgroundImageBrush.set(nullptr);
        m_moreButton.set(nullptr);
        m_moreButtonLabel.set(nullptr);
        m_colorRepresentationComboBox.set(nullptr);
        m_redTextBox.set(nullptr);
        m_greenTextBox.set(nullptr);
        m_blueTextBox.set(nullptr);
        m_hueTextBox.set(nullptr);
        m_saturationTextBox.set(nullptr);
        m_valueTextBox.set(nullptr);
        m_alphaTextBox.set(nullptr);
        m_hexTextBox.set(nullptr);
        m_RgbComboBoxItem.set(nullptr);
        m_HsvComboBoxItem.set(nullptr);
        m_redLabel.set(nullptr);
        m_greenLabel.set(nullptr);
        m_blueLabel.set(nullptr);
        m_hueLabel.set(nullptr);
        m_saturationLabel.set(nullptr);
        m_valueLabel.set(nullptr);
        m_alphaLabel.set(nullptr);
        m_checkerColorBrush.set(nullptr);
    }

    void ColorPicker::changing_root(bool live)
    {
        Control::changing_root(live);
        if (live)
        {
            CreateColorPreviewCheckeredBackground();
            CreateAlphaSliderCheckeredBackground();
        }
        else
        {
            for (size_t i = 0; i < 2; ++i)
            {
                ++revisions[i];
                if (tasks[i]) tasks[i].Cancel();
                tasks[i] = nullptr;
            }
        }
    }

    winrt::Windows::UI::Color ColorPicker::GetCheckerColor()
    {
        if (auto brush = m_checkerColorBrush.get()) return brush.Color();
        if (auto value = FrameworkElement::resource(L"SystemListLowColor"))
            if (auto color = value->try_as<winrt::Windows::UI::Color>()) return *color;
        return { 25, 0, 0, 0 };
    }

    void ColorPicker::CreateColorPreviewCheckeredBackground()
    {
        checker(m_colorPreviewRectangleCheckeredBackgroundImageBrush.get(), m_colorPreviewRectangleGrid.get(), 0);
    }

    void ColorPicker::CreateAlphaSliderCheckeredBackground()
    {
        checker(m_alphaSliderCheckeredBackgroundImageBrush.get(), m_alphaSliderBackgroundRectangle.get(), 1);
    }

    void ColorPicker::checker(Media::ImageBrush const& brush, Element const& part, size_t index)
    {
        if (!brush || !part) return;
        auto revision = ++revisions[index];
        auto& action = tasks[index];
        if (action) action.Cancel();
        action = nullptr;
        int width = static_cast<int>(std::round(part.ActualWidth()));
        int height = static_cast<int>(std::round(part.ActualHeight()));
        if (width <= 0 || height <= 0 || uint64_t(width) * height > UINT32_MAX / 4) return;

        auto color = GetCheckerColor();
        auto channel = [&](uint8_t value) { return static_cast<uint32_t>(value * color.A / 255); };
        uint32_t bgra = channel(color.B) | channel(color.G) << 8 | channel(color.R) << 16 | uint32_t(color.A) << 24;
        auto pixels = std::make_shared<std::vector<uint32_t>>(size_t(width) * height);
        using Action = winrt::Windows::Foundation::IAsyncAction;
        using Status = winrt::Windows::Foundation::AsyncStatus;
        auto generate = [width, height, bgra, pixels](Action const& operation)
        {
            for (int y = 0; y < height; ++y)
            {
                if (operation && operation.Status() == Status::Canceled) return;
                for (int x = 0; x < width; ++x)
                    if ((x / 4 + y / 4) % 2) (*pixels)[size_t(y) * width + x] = bgra;
            }
        };
        auto apply = [weak = get_weak(), target = make_weak(brush), index, revision, pixels, width, height]
        {
            auto owner = weak.get();
            if (!owner || owner->revisions[index] != revision) return;
            owner->tasks[index] = nullptr;
            if (auto current = target.get())
            {
                Media::Imaging::WriteableBitmap bitmap(width, height);
                std::memcpy(bitmap.PixelBuffer().data(), pixels->data(), pixels->size() * sizeof(uint32_t));
                bitmap.Invalidate();
                current.ImageSource(bitmap);
            }
        };
        if (auto queue = DispatcherQueue())
        {
            action = winrt::Windows::System::Threading::ThreadPool::RunAsync(generate);
            action.Completed([queue, apply](Action const&, Status status)
            {
                if (status == Status::Completed) queue.TryEnqueue(apply);
            });
        }
        else
        {
            generate(nullptr);
            apply();
        }
    }
}
