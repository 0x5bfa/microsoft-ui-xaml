// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COLUMNS)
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
#else
#include "Controls.Tabular.TableViewColumn.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    Xaml::GridLength TableViewColumn::DefaultWidth() { return { 120, Xaml::GridUnitType::Pixel }; }

    Data::Binding TableViewColumn::DisplayMemberBinding() { return display.get(); }

    Data::Binding TableViewColumn::CellToolTipBinding() { return tip.get(); }

    Tabular::ITableViewSortComparer TableViewColumn::CustomSortComparer() { return comparer.get(); }

    void TableViewColumn::CustomSortComparer(Tabular::ITableViewSortComparer const& value)
    {
            if (value == comparer.get()) return;
            comparer.set(value);
            NotifyCellContentChanged();
        }
}
#endif
