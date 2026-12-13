// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ListViewBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListViewBase : generated::ListViewBaseT<ListViewBase>
    {
        using Mode = Controls::ListViewSelectionMode;
        using Alignment = Controls::ScrollIntoViewAlignment;
        using Vector = winrt::Windows::Foundation::Collections::IVector<Object>;
        using View = winrt::Windows::Foundation::Collections::IVectorView<Object>;
        using Range = Data::ItemIndexRange;
        using Ranges = winrt::Windows::Foundation::Collections::IVectorView<Range>;
        using Load = winrt::Windows::Foundation::IAsyncOperation<Data::LoadMoreItemsResult>;
        using Animation = Media::Animation::ConnectedAnimation;
        using Location = Controls::SemanticZoomLocation;
        using Time = winrt::Windows::Foundation::TimeSpan;
        using Row = Primitives::SelectorItem;
        using HeaderRow = Controls::ListViewBaseHeaderItem;
        using Operation = winrt::Windows::ApplicationModel::DataTransfer::DataPackageOperation;
        using Package = winrt::Windows::ApplicationModel::DataTransfer::DataPackage;
        using Point = winrt::Windows::Foundation::Point;

        static Mode DefaultSelectionMode() { return Mode::Single; }
        static bool DefaultIsSwipeEnabled() { return true; }
        static bool DefaultIsZoomedInView() { return true; }
        static bool DefaultIsMultiSelectCheckBoxEnabled() { return true; }
        static bool DefaultShowsScrollingPlaceholders() { return true; }
        static double DefaultDataFetchSize() { return 3; }
        static auto DefaultIncrementalLoadingTrigger() { return Controls::IncrementalLoadingTrigger::Edge; }
        Vector SelectedItems() { return selected_items().as<Vector>(); }
        Ranges SelectedRanges();
        void SelectAll();
        void SelectRange(Range const& range) { change_range(range, true, false); }
        void DeselectRange(Range const& range) { change_range(range, false, false); }
        bool multiple() override;
        bool highlighted(int32_t, bool chosen) override { return chosen && SelectionMode() != Mode::None; }
        void activate(int32_t, bool pointer) override;
        void selection_changed(int32_t, int32_t) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void update_state(bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void items_changed(Change const&) override;
        void refresh_items() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void PrepareContainerForItemOverride(Container const&, Object const&) override;
        void ClearContainerForItemOverride(Container const&, Object const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        Peer OnCreateAutomationPeer() override;
        virtual HeaderRow new_header() { return Controls::ListViewHeaderItem{}; }
        virtual Controls::Panel new_panel() { return Controls::ItemsStackPanel{}; }
        void SetDesiredContainerUpdateDuration(Time const& duration) { budget = duration; }
        void ScrollIntoView(Object const& item) { ScrollIntoView(item, Alignment::Default); }
        void ScrollIntoView(Object const&, Alignment);
        Load LoadMoreItemsAsync();
        Animation PrepareConnectedAnimation(hstring const&, Object const&, hstring const&);
        winrt::Windows::Foundation::IAsyncOperation<bool> TryStartConnectedAnimationAsync(Animation, Object, hstring);
        void InitializeViewChange();
        void CompleteViewChange();
        void MakeVisible(Location const&);
        void StartViewChangeFrom(Location const&, Location const&);
        void StartViewChangeTo(Location const&, Location const&);
        void CompleteViewChangeFrom(Location const&, Location const&);
        void CompleteViewChangeTo(Location const&, Location const&);
        bool IsDragSource() { return !!dragItems.get(); }
        void OnPointerMoved(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnDragOver(Xaml::DragEventArgs const&) override;
        void OnDrop(Xaml::DragEventArgs const&) override;
        void watch_press(int32_t, Input::PointerRoutedEventArgs const&);
        bool grabbed(int32_t);
        hstring drop_effect();
        bool horizontal();
        Controls::ScrollViewer scroll_host() { return viewer.get(); }
        Controls::ItemsPresenter items_presenter() { return presenter.get(); }
        Visual location(Object const&);
        void align(Visual const&, double offset);
        int32_t first_visible();
        void restore_scroll(Object const&, bool header, bool footer, double offset);
    protected:
        Container realize(uint32_t, bool prepare = true) override;
    private:
        void range_to(int32_t);
        void change_range(Range const&, bool select, bool clear);
        void read_selection(Data::ISelectionInfo const&);
        int32_t adjacent(mux::runtime::Key, int32_t);
        void bind_presenter(Controls::ItemsPresenter const&);
        void populate();
        void choose_header(Data::ICollectionViewGroup const&, int32_t groupIndex, int32_t first);
        void bind_row(Row const&, int32_t);
        bool content_changing(Row const&, Object const&, int32_t, bool recycling, bool defer = false);
        bool defer_content();
        void placeholder(Row const&, bool);
        void enqueue_phase(Controls::ContainerContentChangingEventArgs const&);
        void run_phases();
        void bring(int32_t, Alignment);
        void viewport_changed();
        void apply_restored_scroll();
        Visual animation_target(Object const&, hstring const&);
        void begin_drag(int32_t, Package const&);
        void finish_drag(Operation);
        int32_t insertion(Point const&);
        bool reorder(Indices, int32_t);
        void set_drag_count(int32_t);
        struct Group
        {
            int32_t first, count;
            weak_ref<HeaderRow> header;
        };
        struct Phase
        {
            explicit Phase(mux::runtime::Lifetime& lifetime) : args(lifetime) {}
            mux::runtime::tracker_ref<Controls::ContainerContentChangingEventArgs> args;
        };
        std::vector<std::unique_ptr<Phase>> phases;
        std::vector<Group> groupRows;
        weak_ref<Controls::ItemsPresenter> presenter;
        weak_ref<Controls::ScrollViewer> viewer;
        struct RowState { int32_t index; bool prepared{}; bool placeholder{}; };
        // The slots own the containers. Remove this non-owning index on recycle.
        std::map<void*, RowState> rowState;
        uint64_t revision{};
        std::chrono::steady_clock::time_point measureStart;
        mux::runtime::tracker_ref<Vector> dragItems{ tracking };
        mux::runtime::tracker_ref<Package> dragData{ tracking };
        mux::runtime::tracker_ref<Load> pendingLoadMore{ tracking };
        mux::runtime::tracker_ref<Object> pendingItemScroll{ tracking };
        mux::runtime::tracker_ref<Object> restoredItem{ tracking };
        std::optional<double> restoredOffset;
        bool restoreHeader{}, restoreFooter{};
        Indices dragIndices;
        Point pressPoint{};
        uint32_t pressPointer{};
        Time budget{ std::chrono::milliseconds(8) };
        Alignment pendingAlignment{};
        Xaml::FocusState zoomFocus{};
        int32_t anchor{ -1 }, dragIndex{ -1 }, targetIndex{ -1 }, pressIndex{ -1 }, pendingIndexScroll{ -1 };
        int32_t visibleStart{ -1 }, visibleEnd{ -1 }, cacheStart{ -1 }, cacheEnd{ -1 };
        bool watchingDrag{}, populating{}, repeat{}, phaseScheduled{}, viewChanging{}, reordering{}, loading{}, readingSelection{};
    };
}
