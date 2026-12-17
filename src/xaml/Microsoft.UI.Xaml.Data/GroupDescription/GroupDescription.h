// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.GroupDescription.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Data/CollectionViewSource/ViewList.h"
#include "xaml/Microsoft.UI.Xaml.Data/PropertyChangedEventArgs/PropertyChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct GroupDescription : generated::GroupDescriptionT<GroupDescription>
    {
        views::List<Object> GroupNames();

        views::List<Data::SortDescription> SortDescriptions();

        Data::CollectionViewComparer CustomSort();
        void CustomSort(Data::CollectionViewComparer const& value);

        Object GroupNameFromItem(Object const& item, int32_t level, hstring const& culture);
        bool NamesMatch(Object const& groupName, Object const& itemName);

        // The base description places every item in the unnamed group. A
        // composable override may provide either a name or a list of names.
        virtual Object GroupNameFromItemCore(Object const&, int32_t, hstring const&);
        virtual bool NamesMatchCore(Object const& a, Object const& b);

        void OnPropertyChanged(Data::PropertyChangedEventArgs const& args);

    protected:
        void notify(std::initializer_list<wchar_t const*> changes);

    private:
        views::Ref<views::List<Object>> names{ tracking };
        views::Ref<views::List<Data::SortDescription>> sorts{ tracking };
        views::Ref<Data::CollectionViewComparer> custom{ tracking };
        bool settingSort{};
    };
}
