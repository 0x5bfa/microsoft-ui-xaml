// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.CommandBarFlyoutCommandBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct CommandBarFlyoutCommandBar : generated::CommandBarFlyoutCommandBarT<CommandBarFlyoutCommandBar>
    {
        using Base = Controls::implementation::CommandBar;
        using Story = Media::Animation::Storyboard;
        using Link = UI::Content::ContentExternalBackdropLink;
        CommandBarFlyoutCommandBar();
        ~CommandBarFlyoutCommandBar();
        Object initial(Property const&) override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void OnOpened(Object const&) override;
        void OnClosing(Object const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void changing_root(bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        void paint(Surface&, Rect const&, double) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void prepared(Commands const&, Commands const&) override;
        void executed(bool) override;
        bool hosted_in_flyout() override { return !!owner.get(); }
        bool allow_collapse() override;
        bool overflow_button(bool) override;
        Story animation(bool opening);
        void play(Story const&);
        void release_commands();
        weak_ref<Controls::CommandBarFlyout> owner;
        weak_ref<Controls::FlyoutPresenter> wrapper;

    private:
        void update_settings(Size const& primary);
        void update_flow(Visual const&, Visual const&);
        void update_backdrop_brush();
        void disconnect_backdrop();
        void connect_backdrop();
        weak_ref<Visual> flowFrom, flowTo;
        weak_ref<Media::SystemBackdrop> connected;
        Link primaryLink{ nullptr }, overflowLink{ nullptr };
        mux::runtime::tracker_ref<Story> active{ tracking };
        std::vector<weak_ref<Visual>> managed;
        std::vector<Primitives::ToggleButton::Checked_revoker> checked;
        std::vector<Primitives::ToggleButton::Unchecked_revoker> unchecked;
        bool labels{}, expandingUp{}, releasing{};
    };
}
