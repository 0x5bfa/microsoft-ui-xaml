// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MenuFlyoutPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MenuFlyoutPresenter : generated::MenuFlyoutPresenterT<MenuFlyoutPresenter>
    {
        using Point = winrt::Windows::Foundation::Point;
        static bool DefaultIsDefaultShadowEnabled() { return true; }
        Object initial(Property const&) override;
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnItemsChanged(Object const&) override;
        Size MeasureOverride(Size const&) override;
        void arrange_core(Rect const&) override;
        void refresh_columns();
        bool move_focus(int step, bool edge);
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        bool close_split();
        weak_ref<Controls::SplitMenuFlyoutItem> activeSplit;
        bool narrow() const { return !touch; }
        bool checks{}, icons{}, shortcuts{}, touch{};
        weak_ref<Controls::MenuFlyout> menu;
        weak_ref<Controls::MenuFlyoutSubItem> expanded;
        std::optional<Point> point;
    private:
        weak_ref<Controls::ScrollViewer> scroller;
    };
}
