// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AppBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AppBar : generated::AppBarT<AppBar>
    {
        AppBar();
        Primitives::AppBarTemplateSettings TemplateSettings();
        virtual void OnOpening(Object const&);
        virtual void OnOpened(Object const&);
        virtual void OnClosing(Object const&);
        virtual void OnClosed(Object const&);
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnRightTapped(Input::RightTappedRoutedEventArgs const&) override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        Visual default_content() override;
        Object initial(Property const&) override;
        void changing_root(bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;

    protected:
        Controls::Grid make_row(bool commands);
        virtual bool hosted_in_flyout() { return false; }
        virtual bool uses_content_height() { return false; }
        virtual float expansion_height() { return contentHeight; }
        virtual void toggle_expansion() { IsOpen(!IsOpen()); }
        bool opens_up();
        bool contains(Visual const&);
        float compactHeight{ 48 }, minimalHeight{ 24 }, contentHeight{};
        weak_ref<Primitives::ButtonBase> more;
        weak_ref<Visual> previousFocus;

    private:
        void open_changed();
        void finish_transition();
        void update_more();
        void update_dismiss();
        void update_settings(float);
        Controls::Page page();
        mux::runtime::tracker_ref<Primitives::AppBarTemplateSettings> settings{ tracking };
        mux::runtime::tracker_ref<Object> pendingEvent{ tracking };
        weak_ref<Xaml::VisualStateGroup> display;
        weak_ref<Visual> dismissRoot;
        Xaml::VisualStateGroup::CurrentStateChanged_revoker stateChanged;
        Primitives::ButtonBase::Click_revoker clicked;
        event_token loadedToken{}, pointerToken{};
        bool live{}, reportedOpen{};
    };
}
