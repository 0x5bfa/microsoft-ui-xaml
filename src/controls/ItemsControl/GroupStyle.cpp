// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.GroupStyle.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::ItemsPanelTemplate GroupStyle::Panel() { return m_Panel.get(); }

    void GroupStyle::Panel(Controls::ItemsPanelTemplate const& value) { assign(m_Panel, value, L"Panel"); }

    Xaml::Style GroupStyle::ContainerStyle() { return m_ContainerStyle.get(); }

    void GroupStyle::ContainerStyle(Xaml::Style const& value) { assign(m_ContainerStyle, value, L"ContainerStyle"); }

    Xaml::Style GroupStyle::HeaderContainerStyle() { return m_HeaderContainerStyle.get(); }

    void GroupStyle::HeaderContainerStyle(Xaml::Style const& value) { assign(m_HeaderContainerStyle, value, L"HeaderContainerStyle"); }

    Controls::StyleSelector GroupStyle::ContainerStyleSelector() { return m_ContainerStyleSelector.get(); }

    void GroupStyle::ContainerStyleSelector(Controls::StyleSelector const& value) { assign(m_ContainerStyleSelector, value, L"ContainerStyleSelector"); }

    Xaml::DataTemplate GroupStyle::HeaderTemplate() { return m_HeaderTemplate.get(); }

    void GroupStyle::HeaderTemplate(Xaml::DataTemplate const& value) { assign(m_HeaderTemplate, value, L"HeaderTemplate"); }

    Controls::DataTemplateSelector GroupStyle::HeaderTemplateSelector() { return m_HeaderTemplateSelector.get(); }

    void GroupStyle::HeaderTemplateSelector(Controls::DataTemplateSelector const& value) { assign(m_HeaderTemplateSelector, value, L"HeaderTemplateSelector"); }

    bool GroupStyle::HidesIfEmpty() { return hide; }

    void GroupStyle::HidesIfEmpty(bool value)
    {
            if (std::exchange(hide, value) != value) notify(L"HidesIfEmpty");
        }

    event_token GroupStyle::PropertyChanged(Data::PropertyChangedEventHandler const& handler) { return changed.add(handler); }

    void GroupStyle::PropertyChanged(event_token const& token) noexcept { changed.remove(token); }

    void GroupStyle::notify(hstring const& name)
    {
            changed.notify(get_strong().as<Controls::GroupStyle>(), Data::PropertyChangedEventArgs(name));
        }
}
