// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_COLORPICKERTEMPLATE)
    ColorPicker::Visual ColorPicker::default_content()
    {
        using GridPart = Controls::Grid;
        GridPart root;
        auto scope = get_self<Xaml::implementation::FrameworkElement>(root.as<Element>());
        scope->scopeRoot = true;
        // Brushes and content presented by nested controls are outside the visual scope.
        auto remember = [scope](hstring const& name, Object const& value)
        {
            scope->namedObjects[name] = [weak = make_weak(value)] { return weak.get(); };
        };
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
            if (std::wstring_view(name) == L"ColorPreviewChecker")
            {
                part.Fill(Media::ImageBrush{});
                remember(L"ColorPreviewRectangleCheckeredBackgroundImageBrush", part.Fill());
            }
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
                remember(L"AlphaSliderCheckeredBackgroundImageBrush", checkerPart.Fill());
                checkerPart.RadiusX(6);
                checkerPart.RadiusY(6);
                grid.Children().Append(checkerPart);
            }
            Shapes::Rectangle track;
            track.Name(alpha ? L"AlphaSliderBackgroundRectangle" : L"ThirdDimensionBackgroundRectangle");
            track.Fill(Media::LinearGradientBrush{});
            remember(alpha ? L"AlphaSliderGradientBrush" : L"ThirdDimensionSliderGradientBrush", track.Fill());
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
        remember(label.Name(), label);
        content.Children().Append(label);
        Controls::FontIcon icon;
        icon.Name(L"MoreGlyph");
        remember(icon.Name(), icon);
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
            remember(name, item);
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

        if (!Template()) sync_spectrum();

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
#else
#include "xaml/Microsoft.UI.Xaml.Controls/ColorPicker/ColorPicker.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ColorPickerSlider/ColorPickerSlider.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ColorPicker/ColorChangedEventArgs.h"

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

    winrt::Windows::UI::Color ColorPicker::DefaultColor() { return { 255, 255, 255, 255 }; }

    int ColorPicker::DefaultMaxHue() { return 359; }

    int ColorPicker::DefaultMaxSaturation() { return 100; }

    int ColorPicker::DefaultMaxValue() { return 100; }

    Controls::Orientation ColorPicker::DefaultOrientation() { return Controls::Orientation::Vertical; }

    Controls::ColorSpectrumComponents ColorPicker::DefaultColorSpectrumComponents() { return Controls::ColorSpectrumComponents::HueSaturation; }

    bool ColorPicker::DefaultIsAlphaSliderVisible() { return true; }

    bool ColorPicker::DefaultIsAlphaTextInputVisible() { return true; }

    bool ColorPicker::DefaultIsColorChannelTextInputVisible() { return true; }

    bool ColorPicker::DefaultIsColorPreviewVisible() { return true; }

    bool ColorPicker::DefaultIsColorSliderVisible() { return true; }

    bool ColorPicker::DefaultIsColorSpectrumVisible() { return true; }

    bool ColorPicker::DefaultIsHexInputVisible() { return true; }

    void ColorPicker::update_state(bool transitions) { UpdateVisualState(transitions); }
}
#endif
