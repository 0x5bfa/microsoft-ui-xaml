// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/BreadcrumbBarItem/BreadcrumbBarItem.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    BreadcrumbBarItem::Visual BreadcrumbBarItem::default_content()
    {
        // ContentControl asks again after Content or its template changes.
        // The bindings below keep the existing presenter and its focus intact.
        if (auto existing = visual.get()) return existing;

        using AP = Automation::AutomationProperties;
        using View = Automation::Peers::AccessibilityView;
        using Presenter = Controls::ContentPresenter;
        Controls::Grid root;
        root.Name(L"PART_LayoutRoot");
        get_self<Xaml::implementation::FrameworkElement>(root.as<Element>())->scopeRoot = true;
        auto group = [&](hstring const& name, std::initializer_list<wchar_t const*> values)
        {
            Xaml::VisualStateGroup states;
            get_self<Xaml::implementation::VisualStateGroup>(states)->name = name;
            for (auto value : values)
            {
                Xaml::VisualState state;
                get_self<Xaml::implementation::VisualState>(state)->name = value;
                states.States().Append(state);
            }
            Xaml::VisualStateManager::GetVisualStateGroups(root).Append(states);
        };
        group(L"ItemTypeStates", { L"Inline", L"EllipsisDropDown" });
        group(L"EllipsisDropDownItemCommonStates", { L"Normal", L"PointerOver", L"Pressed", L"Disabled" });
        group(L"InlineItemTypeStates", { L"Default", L"DefaultRTL", L"LastItem", L"Ellipsis", L"EllipsisRTL" });

        Presenter content;
        content.Name(m_dropdown ? L"PART_EllipsisDropDownItemContentPresenter" :
            m_last ? L"PART_LastItemContentPresenter" : L"PART_ItemContentPresenter");
        AP::SetAccessibilityView(content, View::Raw);
        content.VerticalAlignment(Xaml::VerticalAlignment::Center);
        if (!m_ellipsis)
        {
            if (auto created = m_factoryElement.get()) content.Content(created);
            else
            {
                template_binding(content, Presenter::ContentTemplateProperty(), ContentTemplateProperty());
                template_binding(content, Presenter::ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
                template_binding(content, Presenter::ContentProperty(), ContentProperty());
            }
            template_binding(content, Presenter::ForegroundProperty(), ForegroundProperty());
            template_binding(content, Presenter::FontFamilyProperty(), FontFamilyProperty());
            template_binding(content, Presenter::FontSizeProperty(), FontSizeProperty());
            template_binding(content, Presenter::FontWeightProperty(), FontWeightProperty());
        }
        if (m_dropdown)
        {
            root.Padding({ 11, 7, 11, 9 });
            root.Margin({ 5, 3, 5, 3 });
            root.Children().Append(content);
        }
        else if (m_last)
        {
            content.Padding({ 1, 3, 1, 3 });
            root.Children().Append(content);
        }
        else
        {
            for (auto unit : { GridUnitType::Star, GridUnitType::Auto })
            {
                Controls::ColumnDefinition column;
                column.Width({ 1, unit });
                root.ColumnDefinitions().Append(column);
            }
            Controls::Button button;
            button.Name(L"PART_ItemButton");
            button.IsTabStop(false);
            button.VerticalAlignment(Xaml::VerticalAlignment::Center);
            button.Padding({ 1, 3, 1, 3 });
            AP::SetAccessibilityView(button, View::Raw);
            template_binding(button, IsEnabledProperty(), IsEnabledProperty());
            template_binding(button, BackgroundProperty(), BackgroundProperty());
            template_binding(button, BorderBrushProperty(), BorderBrushProperty());
            template_binding(button, BorderThicknessProperty(), BorderThicknessProperty());
            template_binding(button, CornerRadiusProperty(), CornerRadiusProperty());
            template_binding(button, ForegroundProperty(), ForegroundProperty());
            if (m_ellipsis)
            {
                Controls::TextBlock dots;
                dots.Name(L"PART_EllipsisTextBlock");
                dots.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
                dots.Padding({ 3, 3, 3, 3 });
                dots.Text(L"\xE712");
                AP::SetAccessibilityView(dots, View::Raw);
                button.Content(dots);
            }
            else button.Content(content);
            root.Children().Append(button);
            Controls::TextBlock chevron;
            chevron.Name(L"PART_ChevronTextBlock");
            chevron.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
            chevron.FontSize(12);
            chevron.Padding({ 2, 0, 2, 0 });
            chevron.VerticalAlignment(Xaml::VerticalAlignment::Center);
            AP::SetAccessibilityView(chevron, View::Raw);
            Controls::Grid::SetColumn(chevron, 1);
            root.Children().Append(chevron);
        }
        return root;
    }
}
