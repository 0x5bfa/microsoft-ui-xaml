// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTip.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TeachingTip::Visual TeachingTip::default_content()
    {
        UpdateDefaultBrushes();
        Controls::Border container;
        container.Name(L"Container");
        get_self<Xaml::implementation::FrameworkElement>(container.as<Element>())->scopeRoot = true;
        Controls::Grid root;
        root.Name(L"TailOcclusionGrid");
        root.MinHeight(40);
        root.MaxHeight(520);
        root.MinWidth(320);
        root.MaxWidth(336);
        container.Child(root);
        for (double size : { 8., 10., 0., 10., 8. })
        {
            Xaml::GridLength length = size ? Xaml::GridLength{ size, GridUnitType::Pixel } : Xaml::GridLength{ 1, GridUnitType::Star };
            Controls::ColumnDefinition column;
            Controls::RowDefinition row;
            column.Width(length);
            row.Height(length);
            root.ColumnDefinitions().Append(column);
            root.RowDefinitions().Append(row);
        }

        Controls::Grid content;
        content.Name(L"ContentRootGrid");
        Controls::Grid::SetRow(content, 1);
        Controls::Grid::SetColumn(content, 1);
        Controls::Grid::SetRowSpan(content, 3);
        Controls::Grid::SetColumnSpan(content, 3);
        root.Children().Append(content);
        template_binding(content, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        template_binding(content, Controls::Grid::BorderBrushProperty(), BorderBrushProperty());
        template_binding(content, Controls::Grid::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(content, Controls::Grid::CornerRadiusProperty(), CornerRadiusProperty());
        for (int i = 0; i < 3; ++i)
        {
            Controls::RowDefinition row;
            row.Height({ 1, GridUnitType::Auto });
            content.RowDefinitions().Append(row);
        }
        Controls::Border hero;
        hero.Name(L"HeroContentBorder");
        hero.Child(HeroContent());
        content.Children().Append(hero);

        Controls::Grid body;
        body.Name(L"NonHeroContentRootGrid");
        Controls::Grid::SetRow(body, 1);
        content.Children().Append(body);
        Controls::StackPanel stack;
        stack.Margin({ 16, 14, 16, 16 });
        body.Children().Append(stack);
        Controls::Grid heading;
        stack.Children().Append(heading);
        for (auto unit : { GridUnitType::Auto, GridUnitType::Star })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            heading.ColumnDefinitions().Append(column);
        }
        Controls::Border icon;
        icon.Name(L"IconPresenter");
        icon.Margin({ 0, 0, 8, 0 });
        heading.Children().Append(icon);
        Controls::StackPanel titles;
        titles.Name(L"TitlesStackPanel");
        Controls::Grid::SetColumn(titles, 1);
        heading.Children().Append(titles);
        for (bool title : { true, false })
        {
            Controls::TextBlock label;
            label.Name(title ? L"TitleTextBlock" : L"SubtitleTextBlock");
            label.TextWrapping(TextWrapping::WrapWholeWords);
            template_binding(label, Controls::TextBlock::TextProperty(), title ? TitleProperty() : SubtitleProperty());
            template_binding(label, Controls::TextBlock::ForegroundProperty(), ForegroundProperty());
            titles.Children().Append(label);
        }
        Controls::ContentPresenter presenter;
        presenter.Name(L"MainContentPresenter");
        presenter.Margin({ 0, 12, 0, 0 });
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        stack.Children().Append(presenter);

        Controls::Grid footer;
        stack.Children().Append(footer);
        for (bool action : { true, false })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, GridUnitType::Star });
            footer.ColumnDefinitions().Append(column);
            Controls::Button button;
            button.Name(action ? L"ActionButton" : L"CloseButton");
            button.Margin(action ? Xaml::Thickness{ 0, 12, 4, 0 } : Xaml::Thickness{ 4, 12, 0, 0 });
            template_binding(button, StyleProperty(), action ? ActionButtonStyleProperty() : CloseButtonStyleProperty());
            template_binding(button, ContentProperty(), action ? ActionButtonContentProperty() : CloseButtonContentProperty());
            template_binding(button, Primitives::ButtonBase::CommandProperty(),
                action ? ActionButtonCommandProperty() : CloseButtonCommandProperty());
            template_binding(button, Primitives::ButtonBase::CommandParameterProperty(),
                action ? ActionButtonCommandParameterProperty() : CloseButtonCommandParameterProperty());
            Controls::Grid::SetColumn(button, action ? 0 : 1);
            footer.Children().Append(button);
        }
        Controls::Button alternate;
        alternate.Name(L"AlternateCloseButton");
        alternate.Content(box_value(hstring(L"\x00D7")));
        alternate.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        alternate.VerticalAlignment(Xaml::VerticalAlignment::Top);
        alternate.Width(32);
        alternate.Height(32);
        body.Children().Append(alternate);

        Shapes::Polygon tail;
        tail.Name(L"TailPolygon");
        tail.StrokeThickness(1);
        template_binding(tail, Shapes::Shape::FillProperty(), BackgroundProperty());
        template_binding(tail, Shapes::Shape::StrokeProperty(), BorderBrushProperty());
        root.Children().Append(tail);
        return container;
    }

    void TeachingTip::UpdateDefaultTail()
    {
        auto tail = m_tailPolygon.get();
        if (!tail) return;
        auto show = m_tail != Mode::Auto;
        tail.Visibility(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        if (!show) return;
        bool top = IsPlacementTop(m_tail) || m_tail == Mode::Center;
        bool bottom = IsPlacementBottom(m_tail);
        bool left = IsPlacementLeft(m_tail);
        bool vertical = top || bottom;
        bool nearEdge = m_tail == Mode::TopRight || m_tail == Mode::BottomRight ||
            m_tail == Mode::LeftBottom || m_tail == Mode::RightBottom;
        bool farEdge = m_tail == Mode::TopLeft || m_tail == Mode::BottomLeft ||
            m_tail == Mode::LeftTop || m_tail == Mode::RightTop;
        Controls::Grid::SetRow(tail, vertical ? (top ? 4 : 0) : 2);
        Controls::Grid::SetColumn(tail, vertical ? 2 : (left ? 4 : 0));
        using H = Xaml::HorizontalAlignment;
        using V = Xaml::VerticalAlignment;
        tail.HorizontalAlignment(vertical ? (nearEdge ? H::Left : farEdge ? H::Right : H::Center) : (left ? H::Right : H::Left));
        tail.VerticalAlignment(vertical ? (top ? V::Bottom : V::Top) : (nearEdge ? V::Top : farEdge ? V::Bottom : V::Center));
        tail.Width(vertical ? 20 : 10);
        tail.Height(vertical ? 10 : 20);
        Media::PointCollection points;
        auto point = [&](float x, float y) { points.Append({ x, y }); };
        if (vertical)
        {
            point(0, top ? 0.f : 10.f);
            point(10, top ? 10.f : 0.f);
            point(20, top ? 0.f : 10.f);
        }
        else
        {
            point(left ? 0.f : 10.f, 0);
            point(left ? 10.f : 0.f, 10);
            point(left ? 0.f : 10.f, 20);
        }
        tail.Points(points);
    }

    void TeachingTip::UpdateText()
    {
        go_to_state(Title().empty() ? L"CollapseTitleTextBlock" : L"ShowTitleTextBlock", false);
        go_to_state(Subtitle().empty() ? L"CollapseSubtitleTextBlock" : L"ShowSubtitleTextBlock", false);
        if (applied && !Template())
        {
            GetTemplateChild(L"TitleTextBlock").as<Element>().Visibility(Title().empty() ?
                Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
            GetTemplateChild(L"SubtitleTextBlock").as<Element>().Visibility(Subtitle().empty() ?
                Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
        }
    }

    void TeachingTip::OnContentChanged(Object const&, Object const& next)
    {
        go_to_state(next ? L"Content" : L"NoContent", false);
        if (applied && !Template())
            GetTemplateChild(L"MainContentPresenter").as<Element>().Visibility(
                next ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
    }

    void TeachingTip::UpdateIcon()
    {
        auto settings = TemplateSettings();
        if (!settings) return;
        auto source = IconSource();
        auto icon = source ? source.CreateIconElement() : nullptr;
        settings.IconElement(icon);
        go_to_state(icon ? L"Icon" : L"NoIcon", false);
        if (applied && !Template())
        {
            auto presenter = GetTemplateChild(L"IconPresenter").as<Controls::Border>();
            presenter.Child(icon);
            presenter.Visibility(icon ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
    }

    void TeachingTip::UpdateButtonsState()
    {
        auto action = ActionButtonContent(), close = CloseButtonContent();
        bool header = !close && !IsLightDismissEnabled();
        go_to_state(IsLightDismissEnabled() ? L"LightDismiss" : L"NormalDismiss", false);
        go_to_state(action && close ? L"BothButtonsVisible" : action ? L"ActionButtonVisible" :
            close ? L"CloseButtonVisible" : L"NoButtonsVisible", false);
        go_to_state(header ? L"HeaderCloseButton" : L"FooterCloseButton", false);
        auto button = [&](hstring const& name, Object const& content)
        {
            if (auto part = GetTemplateChild(name).try_as<Controls::Button>())
            {
                Automation::AutomationProperties::SetName(part, unbox_value_or<hstring>(content, hstring{}));
                if (!Template())
                {
                    part.Visibility(content ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
                    Controls::Grid::SetColumn(part, name == L"CloseButton" && action ? 1 : 0);
                    Controls::Grid::SetColumnSpan(part, action && close ? 1 : 2);
                }
            }
        };
        button(L"ActionButton", action);
        button(L"CloseButton", close);
        if (applied && !Template())
        {
            GetTemplateChild(L"AlternateCloseButton").as<Element>().Visibility(
                header ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            GetTemplateChild(L"TitlesStackPanel").as<Element>().Margin({ 0, 0, header ? 28. : 0., 0 });
        }
    }

    void TeachingTip::UpdateHero(Hero placement)
    {
        auto previous = std::exchange(m_heroPlacement, placement);
        bool bottom = placement == Hero::Bottom;
        go_to_state(bottom ? L"HeroContentBottom" : L"HeroContentTop", false);
        if (auto hero = m_heroContentBorder.get(); hero && !Template()) Controls::Grid::SetRow(hero, bottom ? 2 : 0);
        if (previous != placement) Notify(Hooks::onEffectiveHeroContentPlacement);
    }

    void TeachingTip::UpdateDynamicHeroContentPlacementToTop()
    {
        if (HeroContentPlacement() == Hero::Auto) UpdateHero(Hero::Top);
    }

    void TeachingTip::UpdateDynamicHeroContentPlacementToBottom()
    {
        if (HeroContentPlacement() == Hero::Auto) UpdateHero(Hero::Bottom);
    }

    void TeachingTip::UpdateSizeBasedTemplateSettings()
    {
        auto const templateSettingsRef = TemplateSettings();
        if (!templateSettingsRef)
        {
            return;
        }

        auto const& templateSettings = templateSettingsRef;
        auto const [width, height] = [this]()
        {
            if (auto&& contentRootGrid = m_contentRootGrid.get())
            {
                auto const width = contentRootGrid.ActualWidth();
                auto const height = contentRootGrid.ActualHeight();
                return std::make_tuple(width, height);
            }
            return std::make_tuple(0.0, 0.0);
        }();

        switch (m_tail)
        {
        case TeachingTipPlacementMode::Top:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Bottom:
            templateSettings.TopRightHighlightMargin(BottomPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(BottomPlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Left:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(LeftEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Right:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(RightEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::TopLeft:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::TopRight:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::BottomLeft:
            templateSettings.TopRightHighlightMargin(BottomLeftPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(BottomLeftPlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::BottomRight:
            templateSettings.TopRightHighlightMargin(BottomRightPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(BottomRightPlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::LeftTop:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(LeftEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::LeftBottom:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(LeftEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::RightTop:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(RightEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::RightBottom:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(RightEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Auto:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        case TeachingTipPlacementMode::Center:
            templateSettings.TopRightHighlightMargin(OtherPlacementTopRightHighlightMargin(width, height));
            templateSettings.TopLeftHighlightMargin(TopEdgePlacementTopLeftHighlightMargin(width, height));
            break;
        }
    }
}
