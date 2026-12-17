// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COLUMNS)
    Xaml::DataTemplate TableViewRowTemplateSelector::SelectTemplateCore(IInspectable const& item)
    {
        bool group = !!item.try_as<Tabular::TableViewGroupInfo>();
        return Xaml::DataTemplate(Xaml::DataTemplateElementFactory([group]() -> Xaml::UIElement
        {
            if (group) return Tabular::TableViewGroupHeader{};
            return Tabular::TableViewRow{};
        }));
    }
#else
#include "Controls.Tabular.TableViewRowTemplateSelector.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    Xaml::DataTemplate TableViewRowTemplateSelector::SelectTemplateCore(IInspectable const& item, Xaml::DependencyObject const&)
    {
            return SelectTemplateCore(item);
        }
}
#endif
