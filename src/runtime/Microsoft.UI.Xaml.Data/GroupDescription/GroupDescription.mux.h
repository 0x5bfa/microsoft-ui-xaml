// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.GroupDescription.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Data/CollectionViewSource/ViewList.h"
#include "runtime/Microsoft.UI.Xaml.Data/PropertyChangedEventArgs/PropertyChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct GroupDescription : generated::GroupDescriptionT<GroupDescription>
    {
        views::List<Object> GroupNames()
        {
            return views::ensure(names, [weak = get_weak()] {
                if (auto self = weak.get()) self->notify({ L"GroupNames" });
            });
        }

        views::List<Data::SortDescription> SortDescriptions()
        {
            return views::ensure(sorts, [weak = get_weak()] {
                if (auto self = weak.get(); self && !self->settingSort)
                {
                    if (self->sorts.get().Size() && self->CustomSort())
                    {
                        self->custom.set(nullptr);
                        self->notify({ L"CustomSort", L"SortDescriptions" });
                    }
                    else self->notify({ L"SortDescriptions" });
                }
            });
        }

        Data::CollectionViewComparer CustomSort() { return custom.get(); }
        void CustomSort(Data::CollectionViewComparer const& value)
        {
            auto list = sorts.get();
            bool clear = list && list.Size();
            if (!clear && CustomSort() == value) return;
            custom.set(value);
            if (clear)
            {
                settingSort = true;
                views::Failure failure;
                failure.attempt([&] { list.Clear(); });
                settingSort = false;
                failure.attempt([&] { notify({ L"SortDescriptions", L"CustomSort" }); });
                failure.check();
            }
            else notify({ L"CustomSort" });
        }

        Object GroupNameFromItem(Object const& item, int32_t level, hstring const& culture)
        {
            return overridable().GroupNameFromItemCore(item, level, culture);
        }
        bool NamesMatch(Object const& groupName, Object const& itemName)
        {
            return overridable().NamesMatchCore(groupName, itemName);
        }

        // The base description places every item in the unnamed group. A
        // composable override may provide either a name or a list of names.
        virtual Object GroupNameFromItemCore(Object const&, int32_t, hstring const&) { return nullptr; }
        virtual bool NamesMatchCore(Object const& a, Object const& b) { return mux::runtime::same_item(a, b); }

        void OnPropertyChanged(Data::PropertyChangedEventArgs const& args)
        {
            raise<Data::PropertyChangedEventHandler>(L"Microsoft.UI.Xaml.Data.GroupDescription.PropertyChanged",
                get_strong().as<Data::GroupDescription>(), args);
        }

    protected:
        void notify(std::initializer_list<wchar_t const*> changes)
        {
            for (auto name : changes) OnPropertyChanged(make<implementation::PropertyChangedEventArgs>(name));
        }

    private:
        views::Ref<views::List<Object>> names{ tracking };
        views::Ref<views::List<Data::SortDescription>> sorts{ tracking };
        views::Ref<Data::CollectionViewComparer> custom{ tracking };
        bool settingSort{};
    };
}
