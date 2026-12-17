// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.GroupStyle.g.h"
#include "xaml/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct GroupStyle : mux::runtime::Tracked<GroupStyle, GroupStyleT<GroupStyle, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        Controls::ItemsPanelTemplate Panel();
        void Panel(Controls::ItemsPanelTemplate const& value);
        Xaml::Style ContainerStyle();
        void ContainerStyle(Xaml::Style const& value);
        Xaml::Style HeaderContainerStyle();
        void HeaderContainerStyle(Xaml::Style const& value);
        Controls::StyleSelector ContainerStyleSelector();
        void ContainerStyleSelector(Controls::StyleSelector const& value);
        Xaml::DataTemplate HeaderTemplate();
        void HeaderTemplate(Xaml::DataTemplate const& value);
        Controls::DataTemplateSelector HeaderTemplateSelector();
        void HeaderTemplateSelector(Controls::DataTemplateSelector const& value);
        bool HidesIfEmpty();
        void HidesIfEmpty(bool value);
        event_token PropertyChanged(Data::PropertyChangedEventHandler const& handler);
        void PropertyChanged(event_token const& token) noexcept;
    private:
        template<class T> void assign(mux::runtime::tracker_ref<T>& member, T const& value, hstring const& name)
        {
            if (member.get() == value) return;
            member.set(value);
            notify(name);
        }
        void notify(hstring const& name);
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
