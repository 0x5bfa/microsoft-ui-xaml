// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationView : generated::NavigationViewT<NavigationView>
    {
        static void CoerceToGreaterThanZero(double& value) { value = std::max(value, 0.0); }
        Object initial(Property const&) override;
        void update_settings();
        void OnApplyTemplate() override;
        void disconnect_pane();
        void request_back();
        void notify_pane(std::wstring_view name);
        bool notify_closing(Controls::SplitViewPaneClosingEventArgs const& args);
        bool try_dismiss();
        void pane_changed();
        void set_pane_for_interaction(bool open);
        weak_ref<Controls::SplitView> rootSplit;
        Controls::SplitView::PaneOpening_revoker paneOpening;
        Controls::SplitView::PaneOpened_revoker paneOpened;
        Controls::SplitView::PaneClosing_revoker paneClosing;
        Controls::SplitView::PaneClosed_revoker paneClosed;
        Controls::Button::Click_revoker backClick, closeClick, toggleClick;
        bool dismissing{};
        hstring paneToggleLabel;
        uint64_t paneGeneration{};
        mux::runtime::tracker_ref<Controls::NavigationViewTemplateSettings> settings{ tracking };
        Peer OnCreateAutomationPeer() override;
        Xaml::DependencyObject ContainerFromMenuItem(Object const&);
        Object MenuItemFromContainer(Xaml::DependencyObject const&);
        void replaced(Property const&, Object const&, Object const&) override;
        void Expand(Controls::NavigationViewItem const&);
        void Collapse(Controls::NavigationViewItem const&);
        void invoke_item(Object const&);
        Visuals children() override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void update_display_mode(float width);
        float item_height();
        bool modeDirty{ true }, initialized{}, forceClosed{}, adapting{};
        uint64_t selectionGeneration{};
        void trace_selection(uint64_t generation, Object const& previous, Object const& next);
        void select(Object const& value, bool invoked);
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        mux::runtime::tracker_ref<winrt::Windows::Foundation::Collections::IVector<Object>> menu{ tracking }, footer{ tracking };
    };
}
