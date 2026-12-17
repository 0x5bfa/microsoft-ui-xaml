// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TwoPaneView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TwoPaneView : generated::TwoPaneViewT<TwoPaneView>
    {
        TwoPaneView();
        static double DefaultMinWideModeWidth();
        static double DefaultMinTallModeHeight();
        static Xaml::GridLength DefaultPane1Length();
        static Xaml::GridLength DefaultPane2Length();
        static TwoPaneViewWideModeConfiguration DefaultWideModeConfiguration();
        static TwoPaneViewTallModeConfiguration DefaultTallModeConfiguration();

        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool) override;
        Size ArrangeOverride(Size const&) override;

    private:
        enum class Layout { None, OneOnly, TwoOnly, LeftRight, RightLeft, TopBottom, BottomTop };
        void watch_root();
        void update_mode(Size);
        Layout layout{ Layout::None };
        weak_ref<Xaml::XamlRoot> observed;
        Xaml::XamlRoot::Changed_revoker rootChanged;
        weak_ref<Controls::ColumnDefinition> columns[3];
        weak_ref<Controls::RowDefinition> rows[3];
        weak_ref<Controls::ScrollViewer> panes[2];
        Element::Loaded_revoker loadedPane[2];
    };
}
