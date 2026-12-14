// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/InfoBar.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Supply the parts used by InfoBar.xaml when no theme dictionary is installed.
    InfoBar::Visual InfoBar::default_content()
    {
        using Panel = Controls::Primitives::InfoBarPanel;
        using Grid = Controls::Grid;
        using Text = Controls::TextBlock;
        using Presenter = Controls::ContentPresenter;
        using AP = Automation::AutomationProperties;

        Controls::Border frame;
        frame.Name(L"ContentRoot");
        frame.VerticalAlignment(Xaml::VerticalAlignment::Top);
        get_self<Xaml::implementation::FrameworkElement>(frame.as<Xaml::FrameworkElement>())->scopeRoot = true;
        template_binding(frame, Controls::Border::BorderBrushProperty(), BorderBrushProperty());
        template_binding(frame, Controls::Border::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(frame, Controls::Border::CornerRadiusProperty(), CornerRadiusProperty());

        auto group = [&](hstring const& name, std::initializer_list<wchar_t const*> names)
        {
            Xaml::VisualStateGroup states;
            get_self<Xaml::implementation::VisualStateGroup>(states)->name = name;
            for (auto item : names)
            {
                Xaml::VisualState state;
                get_self<Xaml::implementation::VisualState>(state)->name = item;
                states.States().Append(state);
            }
            Xaml::VisualStateManager::GetVisualStateGroups(frame).Append(states);
        };
        group(L"SeverityLevels", { L"Informational", L"Error", L"Warning", L"Success" });
        group(L"IconStates", { L"StandardIconVisible", L"UserIconVisible", L"NoIconVisible" });
        group(L"", { L"CloseButtonVisible", L"CloseButtonCollapsed" });
        group(L"InfoBarVisibility", { L"InfoBarVisible", L"InfoBarCollapsed" });
        group(L"", { L"ForegroundNotSet", L"ForegroundSet" });
        group(L"", { L"BannerContent", L"NoBannerContent" });

        Grid grid;
        grid.MinHeight(48);
        grid.Padding({ 16, 0, 0, 0 });
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        for (auto unit : { GridUnitType::Auto, GridUnitType::Star, GridUnitType::Auto })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            grid.ColumnDefinitions().Append(column);
        }
        for (int i = 0; i < 2; ++i)
        {
            Controls::RowDefinition row;
            row.Height({ 1, GridUnitType::Auto });
            grid.RowDefinitions().Append(row);
        }
        frame.Child(grid);

        Grid standard;
        standard.Name(L"StandardIconArea");
        for (auto name : { L"IconBackground", L"StandardIcon" })
        {
            Text part;
            part.Name(name);
            part.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
            part.FontSize(16);
            part.VerticalAlignment(Xaml::VerticalAlignment::Top);
            part.Margin({ 0, 16, 14, 16 });
            if (standard.Children().Size() == 0)
            {
                part.Text(L"\xF136");
                AP::SetAccessibilityView(part, Automation::Peers::AccessibilityView::Raw);
            }
            standard.Children().Append(part);
        }
        grid.Children().Append(standard);
        Controls::Border custom;
        custom.Name(L"UserIconBox");
        custom.VerticalAlignment(Xaml::VerticalAlignment::Top);
        custom.MaxWidth(16);
        custom.MaxHeight(16);
        custom.Margin({ 0, 16, 14, 16 });
        grid.Children().Append(custom);

        Panel banner;
        Grid::SetColumn(banner, 1);
        banner.Margin({ 0, 0, 16, 0 });
        banner.VerticalOrientationPadding({ 0, 14, 0, 18 });
        auto text = [&](hstring const& name, Identifier const& property, double left, double top)
        {
            Text block;
            block.Name(name);
            block.TextWrapping(Xaml::TextWrapping::WrapWholeWords);
            block.FontSize(14);
            template_binding(block, Text::TextProperty(), property);
            Panel::SetHorizontalOrientationMargin(block, { left, 14, 0, 0 });
            Panel::SetVerticalOrientationMargin(block, { 0, top, 0, 0 });
            banner.Children().Append(block);
        };
        text(L"Title", TitleProperty(), 0, 14);
        text(L"Message", MessageProperty(), 12, 4);
        Presenter action;
        action.VerticalAlignment(Xaml::VerticalAlignment::Top);
        Panel::SetHorizontalOrientationMargin(action, { 16, 8, 0, 0 });
        Panel::SetVerticalOrientationMargin(action, { 0, 12, 0, 0 });
        template_binding(action, Presenter::ContentProperty(), ActionButtonProperty());
        banner.Children().Append(action);
        grid.Children().Append(banner);

        Presenter content;
        content.Name(L"ContentArea");
        Grid::SetColumn(content, 1);
        content.VerticalAlignment(Xaml::VerticalAlignment::Center);
        template_binding(content, Presenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(content, Presenter::ContentProperty(), ContentProperty());
        grid.Children().Append(content);

        Controls::Button close;
        close.Name(L"CloseButton");
        Grid::SetColumn(close, 2);
        template_binding(close, StyleProperty(), CloseButtonStyleProperty());
        template_binding(close, Primitives::ButtonBase::CommandProperty(), CloseButtonCommandProperty());
        template_binding(close, Primitives::ButtonBase::CommandParameterProperty(), CloseButtonCommandParameterProperty());
        if (!CloseButtonStyle())
        {
            close.Width(38);
            close.Height(38);
            close.Margin({ 5, 5, 5, 5 });
            close.VerticalAlignment(Xaml::VerticalAlignment::Top);
        }
        close.Content(Controls::SymbolIcon(Controls::Symbol::Cancel));
        grid.Children().Append(close);
        if (ReadLocalValue(AP::LandmarkTypeProperty()) == Xaml::DependencyProperty::UnsetValue())
            AP::SetLandmarkType(self(), Automation::Peers::AutomationLandmarkType::Custom);
        if (ReadLocalValue(AP::IsDialogProperty()) == Xaml::DependencyProperty::UnsetValue())
            AP::SetIsDialog(self(), true);
        m_defaultContent = true;
        return frame;
    }
}
