// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SelectorBarItem/SelectorBarItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SelectorBarItemAutomationPeer/SelectorBarItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    SelectorBarItem::Visual SelectorBarItem::default_content()
    {
        update(PaddingDescriptor, Source::Style, box_value(Xaml::Thickness{ 12, 10, 12, 7 }));
        update(HorizontalAlignmentDescriptor, Source::Style, box_value(Xaml::HorizontalAlignment::Left));
        update(VerticalAlignmentDescriptor, Source::Style, box_value(Xaml::VerticalAlignment::Center));
        auto panel = ItemContainer::default_content().as<Controls::Grid>();
        for (int i = 0; i < 2; ++i)
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, Xaml::GridUnitType::Auto });
            panel.ColumnDefinitions().Append(column);
        }
        for (auto const& child : panel.Children()) Controls::Grid::SetColumnSpan(child.as<Element>(), 2);
        auto indicator = panel.Children().GetAt(0).as<Controls::Border>();
        indicator.VerticalAlignment(Xaml::VerticalAlignment::Bottom);
        indicator.BorderThickness({ 0, 0, 0, 3 });
        indicator.Height(3);
        indicator.CornerRadius({ 1, 1, 1, 1 });

        Controls::StackPanel row;
        row.Orientation(Controls::Orientation::Horizontal);
        row.Spacing(8);
        template_binding(row, Xaml::FrameworkElement::MarginProperty(), PaddingProperty());
        row.VerticalAlignment(Xaml::VerticalAlignment::Center);
        Controls::Grid::SetColumn(row, 1);

        Controls::ContentPresenter icon;
        icon.Name(L"PART_IconVisual");
        icon.Margin({ -2, 0, -2, 0 });
        icon.VerticalAlignment(Xaml::VerticalAlignment::Center);
        template_binding(icon, Controls::ContentPresenter::ContentProperty(), IconProperty());
        template_binding(icon, Controls::ContentPresenter::ForegroundProperty(), ForegroundProperty());
        row.Children().Append(icon);

        Controls::TextBlock text;
        text.Name(L"PART_TextVisual");
        text.TextWrapping(Xaml::TextWrapping::Wrap);
        text.VerticalAlignment(Xaml::VerticalAlignment::Center);
        template_binding(text, Controls::TextBlock::TextProperty(), TextProperty());
        template_binding(text, Controls::TextBlock::ForegroundProperty(), ForegroundProperty());
        template_binding(text, Controls::TextBlock::FontFamilyProperty(), FontFamilyProperty());
        template_binding(text, Controls::TextBlock::FontSizeProperty(), FontSizeProperty());
        template_binding(text, Controls::TextBlock::FontWeightProperty(), FontWeightProperty());
        row.Children().Append(text);
        panel.Children().InsertAt(0, row);
        return panel;
    }

    SelectorBarItem::Peer SelectorBarItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::SelectorBarItemAutomationPeer(self().as<Controls::SelectorBarItem>());
    }

    void SelectorBarItem::OnApplyTemplate()
    {
        ItemContainer::OnApplyTemplate();
        iconPart = GetTemplateChild(L"PART_IconVisual").try_as<Controls::ContentPresenter>();
        textPart = GetTemplateChild(L"PART_TextVisual").try_as<Controls::TextBlock>();
        update_parts();
    }

    void SelectorBarItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            if (auto icon = iconPart.get(); icon && icon.Content() == Icon()) icon.Content(nullptr);
            iconPart = nullptr;
            textPart = nullptr;
        }
        ItemContainer::replaced(key, old, next);
        if (&key == &IconDescriptor || &key == &TextDescriptor) update_parts();
    }

    void SelectorBarItem::update_parts()
    {
        using Visibility = Xaml::Visibility;
        auto icon = iconPart.get();
        auto text = textPart.get();
        bool hasIcon = !!Icon(), hasText = !Text().empty();
        if (icon) icon.Visibility(hasIcon ? Visibility::Visible : Visibility::Collapsed);
        if (text) text.Visibility(hasText ? Visibility::Visible : Visibility::Collapsed);
        if (icon && text)
        {
            auto parent = node(icon).visual_parent();
            if (parent && parent == node(text).visual_parent())
                parent.Visibility(hasIcon || hasText ? Visibility::Visible : Visibility::Collapsed);
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring SelectorBarItemAutomationPeer::GetLocalizedControlTypeCore()
    {
        return Controls::implementation::bar_resource(L"SelectorBarItemDefaultControlName", L"SelectorBarItem");
    }

    hstring SelectorBarItemAutomationPeer::GetNameCore()
    {
        if (auto item = Owner().try_as<Controls::SelectorBarItem>())
        {
            if (auto name = Automation::AutomationProperties::GetName(item); !name.empty()) return name;
            if (auto text = item.Text(); !text.empty()) return text;
            if (auto child = child_name(); !child.empty()) return child;
        }
        return GetLocalizedControlTypeCore();
    }
}
