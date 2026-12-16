// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.GroupStyle.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct GroupStyle : mux::runtime::Tracked<GroupStyle, GroupStyleT<GroupStyle, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        Controls::ItemsPanelTemplate Panel() { return m_Panel.get(); }
        void Panel(Controls::ItemsPanelTemplate const& value) { assign(m_Panel, value, L"Panel"); }
        Xaml::Style ContainerStyle() { return m_ContainerStyle.get(); }
        void ContainerStyle(Xaml::Style const& value) { assign(m_ContainerStyle, value, L"ContainerStyle"); }
        Xaml::Style HeaderContainerStyle() { return m_HeaderContainerStyle.get(); }
        void HeaderContainerStyle(Xaml::Style const& value) { assign(m_HeaderContainerStyle, value, L"HeaderContainerStyle"); }
        Controls::StyleSelector ContainerStyleSelector() { return m_ContainerStyleSelector.get(); }
        void ContainerStyleSelector(Controls::StyleSelector const& value) { assign(m_ContainerStyleSelector, value, L"ContainerStyleSelector"); }
        Xaml::DataTemplate HeaderTemplate() { return m_HeaderTemplate.get(); }
        void HeaderTemplate(Xaml::DataTemplate const& value) { assign(m_HeaderTemplate, value, L"HeaderTemplate"); }
        Controls::DataTemplateSelector HeaderTemplateSelector() { return m_HeaderTemplateSelector.get(); }
        void HeaderTemplateSelector(Controls::DataTemplateSelector const& value) { assign(m_HeaderTemplateSelector, value, L"HeaderTemplateSelector"); }
        bool HidesIfEmpty() { return hide; }
        void HidesIfEmpty(bool value)
        {
            if (std::exchange(hide, value) != value) notify(L"HidesIfEmpty");
        }
        event_token PropertyChanged(Data::PropertyChangedEventHandler const& handler) { return changed.add(handler); }
        void PropertyChanged(event_token const& token) noexcept { changed.remove(token); }
    private:
        template<class T> void assign(mux::runtime::tracker_ref<T>& member, T const& value, hstring const& name)
        {
            if (member.get() == value) return;
            member.set(value);
            notify(name);
        }
        void notify(hstring const& name)
        {
            changed.notify(get_strong().as<Controls::GroupStyle>(), Data::PropertyChangedEventArgs(name));
        }
        mux::runtime::CollectionEvent<Data::PropertyChangedEventHandler> changed{ tracking };
        bool hide{};
        mux::runtime::tracker_ref<Controls::ItemsPanelTemplate> m_Panel{ tracking };
        mux::runtime::tracker_ref<Xaml::Style> m_ContainerStyle{ tracking };
        mux::runtime::tracker_ref<Xaml::Style> m_HeaderContainerStyle{ tracking };
        mux::runtime::tracker_ref<Controls::StyleSelector> m_ContainerStyleSelector{ tracking };
        mux::runtime::tracker_ref<Xaml::DataTemplate> m_HeaderTemplate{ tracking };
        mux::runtime::tracker_ref<Controls::DataTemplateSelector> m_HeaderTemplateSelector{ tracking };
    };
}
