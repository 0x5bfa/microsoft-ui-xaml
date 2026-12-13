// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.CollectionViewSource.mux.g.h"
#if __has_include("Data.SortDescription.g.h")
#include "Refresh.h"
#endif

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct CollectionViewSource : generated::CollectionViewSourceT<CollectionViewSource>
    {
#if __has_include("Data.SortDescription.g.h")
        using Base = generated::CollectionViewSourceT<CollectionViewSource>;
        using Base::Culture;
        void Culture(hstring const& value) { views::validate_culture(value); Base::Culture(value); }
        views::SortList SortDescriptions();
        views::GroupList GroupDescriptions();
        views::Paths LiveSortingProperties();
        views::Paths LiveFilteringProperties();
        views::Paths LiveGroupingProperties();
        Data::CollectionViewComparer CustomSort() { return custom.get(); }
        void CustomSort(Data::CollectionViewComparer const&);
        event_token Filter(Data::FilterEventHandler const&);
        void Filter(event_token const&) noexcept;
        void Refresh();
        views::wf::IClosable DeferRefresh();
#endif

    private:
        void replacing(Property const&, Object const&, Object const&) override;
        void changed(Property const&) override;
        void rebuild();
        uint64_t generation{};
#if __has_include("Data.SortDescription.g.h")
        views::Ref<views::SortList> sorts{ tracking };
        views::Ref<views::GroupList> groups{ tracking };
        views::Ref<views::Paths> sortPaths{ tracking }, filterPaths{ tracking }, groupPaths{ tracking };
        views::Ref<Data::CollectionViewComparer> custom{ tracking }, forwarded{ tracking };
        views::Ref<views::wf::IClosable> deferral{ tracking };
        views::Ref<Data::CollectionViewFilter> wrapper{ tracking };
        void replaced(Property const&, Object const&, Object const&) override;
        hstring forwardedCulture;
        unsigned deferred{};
        bool copying{}, pendingView{}, pendingRules{}, settingSort{}, filterChanged{}, restoringCulture{};
        static constexpr std::wstring_view filterEvent = L"Microsoft.UI.Xaml.Data.CollectionViewSource.Filter";
        bool requested() const;
        void rules_changed();
        void flush(Data::ICollectionView const&, uint64_t epoch);
        void copy(views::Shape const&, uint64_t epoch);
        void end_defer();
#endif
    };
}
