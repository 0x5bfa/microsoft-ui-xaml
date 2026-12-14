// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CommandBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CommandBar : generated::CommandBarT<CommandBar>
    {
        using Command = Controls::ICommandBarElement;
        using Commands = std::vector<Command>;
        using List = winrt::Windows::Foundation::Collections::IObservableVector<Command>;
        using Presenter = Controls::CommandBarOverflowPresenter;

        CommandBar();
        static List make_list(std::function<void(Commands const&, Commands const&)> changed);
        static bool DefaultIsDynamicOverflowEnabled() { return true; }
        Object initial(Property const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool) override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void OnOpening(Object const&) override;
        void OnClosing(Object const&) override;
        void OnClosed(Object const&) override;
        void update_state(bool) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        bool navigate(mux::runtime::Key key, bool overflow);
        void reset_presenters();
        Presenter overflow_view();

    protected:
        using Key = mux::runtime::Key;
        bool uses_content_height() override;
        float expansion_height() override { return contentHeight + overflowSize.Height; }
        void toggle_expansion() override;
        virtual void executed(bool secondary);
        virtual bool allow_collapse() { return true; }
        virtual bool overflow_button(bool automatic);
        virtual void prepared(Commands const& primary, Commands const& secondary);
        void refresh();
        bool focus_command(bool overflow, bool last);
        weak_ref<Controls::ItemsControl> primaryView;
        mux::runtime::tracker_ref<Presenter> secondaryView{ tracking };
        Size overflowSize{};
        // A flyout applies the same primary label layout to every button.
        std::optional<bool> flyoutLabels;
        bool hasPrimary{}, hasSecondary{}, hasBottomLabel{}, customHeight{}, showMore{};

    private:
        void commands_changed(Commands const&, Commands const&);
        Commands choose_overflow(Commands const&, double available);
        void populate(Commands const&, Commands const&, bool menu);
        void present(bool open);
        void set_overflow_metrics(Size const&);
        void set_more_visibility(bool visible);
        void close_children();
        std::map<void*, double> primaryWidths;
        mux::runtime::tracker_ref<Controls::AppBarSeparator> divider{ tracking };
        mux::runtime::tracker_ref<Controls::Flyout> popup{ tracking };
        double lastWidth{ INFINITY };
        bool refreshing{}, pendingRefresh{}, fromButton{}, embedded{}, hiding{};
    };
}
