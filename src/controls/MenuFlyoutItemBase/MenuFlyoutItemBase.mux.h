// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MenuFlyoutItemBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MenuFlyoutItemBase : generated::MenuFlyoutItemBaseT<MenuFlyoutItemBase>
    {
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const& args) override { OnPointerCaptureLost(args); }
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnKeyUp(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        void paint(Surface&, Rect const&, double) override;
        Visual default_content() override;
        Controls::MenuFlyoutPresenter parent_presenter();
        virtual bool actionable() const { return true; }
        virtual bool expanded() { return false; }
        virtual std::optional<bool> check_state() { return {}; }
        virtual bool has_icon() { return false; }
        virtual void hover(bool) {}
    protected:
        bool over{}, pressed{};
        mux::runtime::Key pressedKey{};
        weak_ref<Controls::TextBlock> mark, arrow, shortcut;
        weak_ref<Controls::ContentPresenter> iconPart;
        mux::runtime::tracker_ref<Media::Brush> stateBrush{ tracking };
    };
}
