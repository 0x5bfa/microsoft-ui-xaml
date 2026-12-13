// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Tightens a tool/menu button's L3 flyout to match WinUI 2 (zero presenter padding). The background,
    // border and corner are inherited from the framework's default FlyoutPresenter style so they stay
    // theme-aware (following RequestedTheme and theme switches). If that style is somehow not reachable,
    // falls back to explicitly re-supplying the acrylic surface so the flyout is never left bare.
    inline void ApplyInkToolbarFlyoutStyle(Controls::Flyout const& flyout)
    {
        auto application = Xaml::Application::Current();
        auto resources = application ? application.Resources() : Xaml::ResourceDictionary{};

        Xaml::Style style{ winrt::xaml_typename<Controls::FlyoutPresenter>() };
        auto setters = style.Setters();
        setters.Append(Xaml::Setter{ Controls::Control::PaddingProperty(), winrt::box_value(Xaml::Thickness{ 0, 0, 0, 0 }) });
        setters.Append(Xaml::Setter{ Xaml::FrameworkElement::MinWidthProperty(), winrt::box_value(0.0) });
        setters.Append(Xaml::Setter{ Xaml::FrameworkElement::MinHeightProperty(), winrt::box_value(0.0) });

        if (auto defaultStyle = resources.TryLookup(winrt::box_value(L"DefaultFlyoutPresenterStyle")).try_as<Xaml::Style>())
        {
            style.BasedOn(defaultStyle);
        }
        else
        {
            setters.Append(Xaml::Setter{ Controls::Control::BorderThicknessProperty(), winrt::box_value(Xaml::Thickness{ 1, 1, 1, 1 }) });
            if (auto background = resources.TryLookup(winrt::box_value(L"AcrylicBackgroundFillColorDefaultBrush")))
            {
                setters.Append(Xaml::Setter{ Controls::Control::BackgroundProperty(), background });
            }
            if (auto borderBrush = resources.TryLookup(winrt::box_value(L"SurfaceStrokeColorDefaultBrush")))
            {
                setters.Append(Xaml::Setter{ Controls::Control::BorderBrushProperty(), borderBrush });
            }
            if (auto cornerRadius = resources.TryLookup(winrt::box_value(L"ControlCornerRadius")))
            {
                setters.Append(Xaml::Setter{ Controls::Control::CornerRadiusProperty(), cornerRadius });
            }
        }

        flyout.FlyoutPresenterStyle(style);
    }

    inline Controls::Control FindFlyoutControl(Xaml::DependencyObject const& root, std::wstring_view name)
    {
        auto visual = root.try_as<Xaml::UIElement>();
        if (!visual) return nullptr;
        for (auto const& child : Xaml::implementation::UIElement::node(visual).children())
        {
            if (auto control = child.try_as<Controls::Control>(); control && control.Name() == name)
                return control;
            if (auto found = FindFlyoutControl(child, name)) return found;
        }
        return nullptr;
    }

    inline Controls::InkToolbarFlyoutItem MakeFlyoutItem(
        std::wstring_view name,
        std::wstring_view automationId,
        Controls::InkToolbarFlyoutItemKind kind,
        wchar_t const* glyph,
        wchar_t const* labelResourceKey)
    {
        Controls::InkToolbarFlyoutItem item{};
        item.Name(winrt::hstring{ name });
        item.Kind(kind);
        Automation::AutomationProperties::SetAutomationId(item, winrt::hstring{ automationId });

        Controls::Grid grid{};
        Controls::ColumnDefinition iconColumn{};
        iconColumn.Width(Xaml::GridLengthHelper::FromValueAndType(0, Xaml::GridUnitType::Auto));
        Controls::ColumnDefinition textColumn{};
        textColumn.Width(Xaml::GridLengthHelper::FromValueAndType(0, Xaml::GridUnitType::Auto));
        grid.ColumnDefinitions().Append(iconColumn);
        grid.ColumnDefinitions().Append(textColumn);

        Controls::TextBlock icon{};
        icon.FontFamily(Xaml::Media::FontFamily{ L"Segoe Fluent Icons, Segoe MDL2 Assets" });
        icon.FontSize(16.0);
        icon.Text(winrt::hstring{ glyph });
        icon.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        icon.VerticalAlignment(Xaml::VerticalAlignment::Center);
        icon.Margin(Xaml::ThicknessHelper::FromLengths(12, 0, 12, 0));
        // Without this, high contrast paints a black plate behind the glyph instead of letting the
        // item's selection background show through.
        icon.HighContrastAdjustment(Xaml::ElementHighContrastAdjustment::None);
        Controls::Grid::SetColumn(icon, 0);
        grid.Children().Append(icon);

        // Localized display name for the flyout item (UWP IDS_INKTOOLBAR_ERASER* via PutLocalizedContent).
        // Guard the lookup: a missing resource degrades to an empty label instead of propagating out of
        // OnApplyTemplateCore (parity with InkToolbarToolButton::OnApplyTemplate).
        Controls::TextBlock text{};
        try
        {
            text.Text(ink::String(labelResourceKey));
        }
        catch (winrt::hresult_error const& e)
        {
            ink::Log(e.code(), L"flyout item label lookup");
        }
        text.VerticalAlignment(Xaml::VerticalAlignment::Center);
        text.Margin(Xaml::ThicknessHelper::FromLengths(0, 0, 12, 0));
        text.HighContrastAdjustment(Xaml::ElementHighContrastAdjustment::None);
        Controls::Grid::SetColumn(text, 1);
        grid.Children().Append(text);

        item.Content(grid);
        return item;
    }
}
