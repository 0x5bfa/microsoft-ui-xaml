// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabView : generated::TabViewT<TabView>
    {
        using Tab = Controls::TabViewItem;
        using Strip = Controls::ListView;
        using View = Controls::TabView;
        using Container = Xaml::DependencyObject;
        using Change = winrt::Windows::Foundation::Collections::IVectorChangedEventArgs;
        using Vector = winrt::Windows::Foundation::Collections::IVector<Object>;
        using Point = winrt::Windows::Foundation::Point;
        using ScreenPoint = winrt::Windows::Graphics::PointInt32;
        using ScreenRect = winrt::Windows::Graphics::RectInt32;
        using PointerSource = UI::Input::InputNonClientPointerSource;
        static bool DefaultIsAddTabButtonVisible() { return true; }
        static bool DefaultCanReorderTabs() { return true; }
        static bool DefaultAllowDropTabs() { return true; }
        static int32_t DefaultSelectedIndex() { return 0; }
        TabView();
        ~TabView();
        Container ContainerFromIndex(int32_t);
        Container ContainerFromItem(Object const&);
        Visual default_content() override;
        void OnApplyTemplate() override;
        Peer OnCreateAutomationPeer() override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void close(Tab const&, bool pointer);
        bool move_focus(bool);
        void reorder(Tab const&, bool);
        void tab_prepared(Tab const&);
        void update_content();
        void update_states();
        void update_widths();
        void drag_over(Xaml::DragEventArgs const&);
        void drop(Xaml::DragEventArgs const&);
        void external_drag(bool);

    private:
        template<class Args>
        void notify(std::wstring_view name, Args const& args)
        {
            using Handler = winrt::Windows::Foundation::TypedEventHandler<View, Args>;
            raise<Handler>(name, self().as<View>(), args);
        }
        void disconnect();
        void connect_strip(Strip const&);
        void connect_scroll();
        void update_scroll();
        void configure();
        void items_changed(Change const&);
        void selection_changed(Controls::SelectionChangedEventArgs const&);
        void drag_start(Controls::DragItemsStartingEventArgs const&);
        void drag_completed(Controls::DragItemsCompletedEventArgs const&);
        void select();
        bool shortcut(mux::runtime::Key, bool);
        void move_to(Tab const&, int32_t);
        bool enabled_at(int32_t);
        Tab tab_at(int32_t);
        Tab tab_for(Object const&);
        Tab selected_tab();
        weak_ref<Strip> strip;
        weak_ref<Controls::Button> add;
        weak_ref<Controls::ContentPresenter> body, header, footer;
        weak_ref<Controls::ScrollViewer> scroller;
        weak_ref<Primitives::RepeatButton> decrease, increase;
        weak_ref<Controls::ColumnDefinition> column;
        std::vector<std::function<void()>> detach;
        mux::runtime::tracker_ref<Tab> dragging{ tracking };
        bool changing{}, preparing{}, resizing{}, pointerInside{}, delayResize{}, dragOver{}, acceleratorSet{};
        double available{}, tabWidth{};

        void watch_window(bool);
        void detach_window();
        void update_region();
        void entering(UI::Input::EnteringMoveSizeEventArgs const&);
        void moving(UI::Input::WindowRectChangingEventArgs const&);
        void exited();
        void tear_out(Tab const&);
        void merge(ScreenPoint const&);
        Tab hit_tab(Point const&);
        int32_t insertion(ScreenPoint const&);
        UI::WindowId window_id();
        static Rect bounds(Element const&);
        enum class Move { Idle, Starting, Within, TornOut };
        Move phase{};
        PointerSource pointerSource{ nullptr };
        event_token enterToken{}, enteredToken{}, moveToken{}, exitToken{};
        UI::WindowId registered{}, movingWindow{};
        std::optional<ScreenRect> caption;
        Point origin{}, offset{};
        weak_ref<View> containing;
        mux::runtime::tracker_ref<Tab> movingTab{ tracking };
        mux::runtime::tracker_ref<Object> movingItem{ tracking };
    };
}
