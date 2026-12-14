// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#ifdef MUX_PRERELEASE
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewCellsPanel/TableViewCellsPanel.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumn/TableViewColumn.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewRowTemplateSelector/TableViewRowTemplateSelector.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewTemplateColumn/TableViewTemplateColumn.mux.h"
#endif

#ifdef MUX_PRERELEASE
namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    void TableViewColumn::DisplayMemberBinding(Data::Binding const& value)
    {
        if (value == display.get()) return;
        display.set(value);
        NotifyCellContentChanged();
    }

    void TableViewColumn::CellToolTipBinding(Data::Binding const& value)
    {
        if (value == tip.get()) return;
        tip.set(value);
        NotifyCellContentChanged();
    }

    void TableViewColumn::NotifyCellContentChanged()
    {
        if (refresh) refresh();
    }

    void TableViewColumn::changed(Property const& key)
    {
        if (&key == &WidthDescriptor || &key == &MinWidthDescriptor || &key == &MaxWidthDescriptor)
        {
            if (auto owner = table.get()) get_self<TableView>(owner)->update_columns();
        }
        else if (&key != &ActualWidthDescriptor && &key != &SortDirectionDescriptor) NotifyCellContentChanged();
    }

    void TableViewColumn::set_width(double value)
    {
        auto minimum = std::max(0., MinWidth());
        auto maximum = std::max(minimum, MaxWidth());
        update(ActualWidthDescriptor, Source::Inherited, box_value(std::clamp(value, minimum, maximum)));
    }

    hstring TableViewColumn::GetSortMemberPathCore()
    {
        if (auto path = SortMemberPath(); !path.empty()) return path;
        auto binding = DisplayMemberBinding();
        if (binding && !binding.Source() && !binding.RelativeSource() && binding.ElementName().empty())
            if (auto path = binding.Path()) return path.Path();
        return {};
    }

    Xaml::FrameworkElement TableViewColumn::GenerateElementCore(Object const&)
    {
        auto binding = DisplayMemberBinding();
        if (!binding) return nullptr;
        Controls::TextBlock text;
        text.VerticalAlignment(Xaml::VerticalAlignment::Center);
        text.TextTrimming(Xaml::TextTrimming::CharacterEllipsis);
        text.SetBinding(Controls::TextBlock::TextProperty(), binding);
        return text;
    }

    Xaml::FrameworkElement TableViewTemplateColumn::GenerateElementCore(Object const& data)
    {
        if (auto templateValue = CellTemplate())
            return templateValue.LoadContent().try_as<Xaml::FrameworkElement>();
        return TableViewColumn::GenerateElementCore(data);
    }

    TableViewCellsPanel::Size TableViewCellsPanel::MeasureOverride(Size const& available)
    {
        Size result{};
        for (auto const& child : children())
        {
            child.Measure({ INFINITY, available.Height });
            result.Width += child.DesiredSize().Width;
            result.Height = std::max(result.Height, child.DesiredSize().Height);
        }
        return result;
    }

    TableViewCellsPanel::Size TableViewCellsPanel::ArrangeOverride(Size const& size)
    {
        bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        float x = rtl ? size.Width : 0;
        for (auto const& child : children())
        {
            auto width = child.DesiredSize().Width;
            if (rtl) x -= width;
            child.Arrange({ x, 0, width, size.Height });
            if (!rtl) x += width;
        }
        return size;
    }

    Xaml::DataTemplate TableViewRowTemplateSelector::SelectTemplateCore(IInspectable const& item)
    {
        bool group = !!item.try_as<Tabular::TableViewGroupInfo>();
        return Xaml::DataTemplate(Xaml::DataTemplateElementFactory([group]() -> Xaml::UIElement
        {
            if (group) return Tabular::TableViewGroupHeader{};
            return Tabular::TableViewRow{};
        }));
    }
}
#endif
