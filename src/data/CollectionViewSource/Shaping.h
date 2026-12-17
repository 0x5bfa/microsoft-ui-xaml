// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CollectionView.h"
#include "Refresh.h"
#include "SortKeys.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    struct Watch
    {
        explicit Watch(mux::runtime::Lifetime& owner) : target(owner) {}
        ~Watch();
        Ref<Value> target;
        Xaml::DependencyProperty property{ nullptr };
        event_token token{};
        bool vector{};
    };

    enum LiveKind : unsigned { Sorting = 1, Filtering = 2, Grouping = 4, All = 7 };

    struct Row
    {
        Row(mux::runtime::Lifetime& tracking, Value const& value, uint64_t serial) :
            item(tracking), id(serial) { item.set(value); }
        Ref<Value> item;
        uint64_t id;
        uint32_t index{};
        SortKeys keys;
        std::vector<std::vector<Slot<Value>>> names;
        std::vector<std::unique_ptr<Watch>> watches;
        bool accepted{};
        unsigned dirty{};
    };
    using Rows = std::vector<std::shared_ptr<Row>>;
    using Ordered = std::vector<Row*>;
    using Order = std::vector<uint64_t>;

    struct Rules
    {
        SortOrder sort;
        Data::CollectionViewFilter filter;
        std::vector<Data::GroupDescription> groups;
        std::map<hstring, unsigned> paths;
        bool before(Row const*, Row const*) const;
    };

    struct ShapedView : implements<ShapedView, Shape, Live, View>
    {
        auto get_weak() { return public_weak<ShapedView>(); }
        Value SourceCollection() { return observer.source.get(); }
        bool CanSort() const { return true; }
        bool CanFilter() const { return true; }
        bool CanGroup() const { return true; }
        SortList SortDescriptions();
        GroupList GroupDescriptions();
        Data::CollectionViewFilter Filter() { return filter.get(); }
        void Filter(Data::CollectionViewFilter const& value) { filter.set(value); request(); }
        Data::CollectionViewComparer CustomSort() { return custom.get(); }
        void CustomSort(Data::CollectionViewComparer const&);
        hstring Culture() const { tracking.check_thread(); return culture; }
        void Culture(hstring const& value) { tracking.check_thread(); validate_culture(value); culture = value; request(); }
        void Refresh() { request(); }
        wf::IClosable DeferRefresh();

        bool CanChangeLiveSorting() const { return true; }
        bool CanChangeLiveFiltering() const { return true; }
        bool CanChangeLiveGrouping() const { return true; }
        Request IsLiveSorting() { return live(Sorting); }
        Request IsLiveFiltering() { return live(Filtering); }
        Request IsLiveGrouping() { return live(Grouping); }
        void IsLiveSorting(Request const& value) { set_live(Sorting, value, L"IsLiveSorting"); }
        void IsLiveFiltering(Request const& value) { set_live(Filtering, value, L"IsLiveFiltering"); }
        void IsLiveGrouping(Request const& value) { set_live(Grouping, value, L"IsLiveGrouping"); }
        Paths LiveSortingProperties() { return paths(sortPaths, Sorting); }
        Paths LiveFilteringProperties() { return paths(filterPaths, Filtering); }
        Paths LiveGroupingProperties() { return paths(groupPaths, Grouping); }

    private:
        Ref<SortList> sorts{ tracking };
        Ref<GroupList> descriptions{ tracking };
        Ref<Data::CollectionViewComparer> custom{ tracking };
        Ref<Data::CollectionViewFilter> filter{ tracking };
        Ref<Paths> sortPaths{ tracking }, filterPaths{ tracking }, groupPaths{ tracking };
        std::vector<std::unique_ptr<Watch>> descriptionWatches;
        hstring culture;
        unsigned liveMask{}, deferred{};
        bool active{}, busy{}, pending{}, catchUp{}, settingSort{}, stale{}, posted{}, restoring{};
        uint64_t serial{};
        Rows rows;
        Ordered sorted;
        Order order;

        bool writable() const override;
        void recover(hresult_error const&);
        void source_changed(Change, uint32_t) override;
        void request(bool liveOnly = false);
        void drain();
        Rules rules();
        void rebuild(bool liveOnly);
        void evaluate(std::shared_ptr<Row> const&, Rules const&, unsigned kinds);
        void apply(Ordered const&, Rules const&, bool reset, bool liveOnly, uint64_t replacement = 0);
        void synchronize(Ordered const&, Failure&, uint64_t replacement);
        void restore();
        void schedule();
        Request live(unsigned);
        void set_live(unsigned, Request const&, hstring const&);
        Paths paths(Ref<Paths>&, unsigned);
        void observe(std::shared_ptr<Row> const&, Rules const&);
    };
}
