// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.GroupDescription.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    views::List<GroupDescription::Object> GroupDescription::GroupNames()
    {
            return views::ensure(names, [weak = get_weak()] {
                if (auto self = weak.get()) self->notify({ L"GroupNames" });
            });
        }

    views::List<Data::SortDescription> GroupDescription::SortDescriptions()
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

    Data::CollectionViewComparer GroupDescription::CustomSort() { return custom.get(); }

    void GroupDescription::CustomSort(Data::CollectionViewComparer const& value)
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

    GroupDescription::Object GroupDescription::GroupNameFromItem(Object const& item, int32_t level, hstring const& culture)
    {
            return overridable().GroupNameFromItemCore(item, level, culture);
        }

    bool GroupDescription::NamesMatch(Object const& groupName, Object const& itemName)
    {
            return overridable().NamesMatchCore(groupName, itemName);
        }

    GroupDescription::Object GroupDescription::GroupNameFromItemCore(Object const&, int32_t, hstring const&) { return nullptr; }

    bool GroupDescription::NamesMatchCore(Object const& a, Object const& b) { return mux::runtime::same_item(a, b); }

    void GroupDescription::OnPropertyChanged(Data::PropertyChangedEventArgs const& args)
    {
            raise<Data::PropertyChangedEventHandler>(L"Microsoft.UI.Xaml.Data.GroupDescription.PropertyChanged",
                get_strong().as<Data::GroupDescription>(), args);
        }

    void GroupDescription::notify(std::initializer_list<wchar_t const*> changes)
    {
            for (auto name : changes) OnPropertyChanged(make<implementation::PropertyChangedEventArgs>(name));
        }
}
