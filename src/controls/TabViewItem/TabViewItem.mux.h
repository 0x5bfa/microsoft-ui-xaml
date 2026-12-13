// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabViewItem.mux.g.h"
#include "Controls.TabViewItemTemplateSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabViewItem : generated::TabViewItemT<TabViewItem>
    {
        using Tab = Controls::TabViewItem;
        using View = Controls::TabView;
        using Button = Controls::Button;
        using CloseArgs = Controls::TabViewTabCloseRequestedEventArgs;
        TabViewItem();
        static bool DefaultIsClosable() { return true; }
        Visual default_content() override;
        void paint(Surface&, Rect const&, double) override;
        void OnApplyTemplate() override;
        Peer OnCreateAutomationPeer() override;
        Size ArrangeOverride(Size const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void update_state(bool) override;
        void raise_close(CloseArgs const&);
        void update_width(double);
        void adjacent(wchar_t const*, bool, bool);
        weak_ref<View> view;
        weak_ref<Button> closeButton;
    private:
        void refresh_header();
        void geometry(Size);
        void request_close();
        void pointer_state();
        weak_ref<Controls::ContentPresenter> headerHost;
        weak_ref<Controls::ContentControl> iconHost;
        weak_ref<Controls::Grid> tabContainer, dragVisual;
        weak_ref<Controls::Border> bottomLine;
        weak_ref<Controls::ToolTip> tooltip;
        weak_ref<Visual> separator, backgroundPath;
        event_token clickToken{};
        Size lastSize{};
        uint32_t middlePointer{};
        bool middlePressed{}, tooltipSet{};
    };
}
