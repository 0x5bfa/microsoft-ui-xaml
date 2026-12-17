// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableView : generated::TableViewT<TableView>
    {
        Peer OnCreateAutomationPeer() override;
        using Column = Tabular::TableViewColumn;
        using Direction = Tabular::SortDirection;
        using List = winrt::Windows::Foundation::Collections::IVector<Object>;
        using Options = Xaml::BringIntoViewOptions;
        TableView();
        ~TableView();
        void Select(int32_t);
        void Deselect(int32_t index) { if (IsSelected(index)) DeselectAll(); }
        void DeselectAll();
        bool IsSelected(int32_t index) { return index >= 0 && index == SelectedIndex(); }
        int32_t IndexOf(Object const&);
        void StartBringItemIntoView(int32_t, Options const&);
        void StartBringItemIntoView(Object const& item, Options const& options) { StartBringItemIntoView(IndexOf(item), options); }
        bool SortByColumn(Column const&, Direction);
        bool ToggleSortDirection(Column const&);
        bool ClearSort();
        void CollapseGroup(Object const& key) { expand(key, false); }
        void ExpandGroup(Object const& key) { expand(key, true); }
        void ExpandAllGroups() { expand(nullptr, true); }
        void CollapseAllGroups() { expand(nullptr, false); }
        void replaced(Property const&, Object const&, Object const&) override;
        Visual default_content() override;
        Size MeasureOverride(Size const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        Visual make_row(Object const&);
        void refresh();
        void update_columns();
        bool begin_reorder(Column const&);
        bool reorder(double, bool commit);
        void preview_reorder(Column const&, Column const&);
        void cancel_reorder();
        weak_ref<Column> dragged;
        List displayed() { return rows.get(); }
        weak_ref<Controls::ItemsRepeater> repeater;
        weak_ref<Tabular::TableViewCellsPanel> headers;
        weak_ref<Controls::ScrollViewer> viewer;
        weak_ref<Controls::ContentPresenter> empty;
        std::vector<Column> visible_columns();
    private:
        template<class Args> void emit(std::wstring_view name, Args const& args)
        {
            raise<winrt::Windows::Foundation::TypedEventHandler<Tabular::TableView, Args>>(
                name, self().as<Tabular::TableView>(), args);
        }
        void select(int32_t, Object const&);
        void expand(Object const& key, bool expanded);
        void order(std::vector<Object>&);
        void rebuild();
        mux::runtime::tracker_ref<List> rows{ tracking }, collapsed{ tracking };
        mux::runtime::tracker_ref<Column> sorted{ tracking };
        mux::runtime::tracker_ref<Controls::ItemsSourceView> source{ tracking };
        Direction direction{};
        event_token sourceToken{};
        bool sorting{}, refreshing{}, pending{};
        double availableWidth{};
    };
}
