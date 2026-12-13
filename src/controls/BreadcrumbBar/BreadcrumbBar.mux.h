// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.BreadcrumbBar.mux.g.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct BreadcrumbBar : generated::BreadcrumbBarT<BreadcrumbBar>
    {
        BreadcrumbBar();
        void prepare() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPreviewKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;

        void Arranged(int32_t first, bool overflow);
        void RaiseItemClicked(Object const& item, int32_t index);
        void OpenFlyout(Controls::BreadcrumbBarItem const& ellipsis);
        void CloseFlyout();
        Visual CreateItem(Xaml::ElementFactoryGetArgs const&, bool dropdown);

    private:
        using Repeater = Controls::ItemsRepeater;
        void Disconnect();
        void ResetFlyout();
        Repeater CreateFlyoutItems(Controls::Flyout const& flyout);
        void UpdateSource();
        void RefreshItems();
        void PrepareItem(Repeater const&, Visual const&, int32_t index, bool dropdown);
        void OnGettingFocus(Input::GettingFocusEventArgs const&);
        bool FocusItem(int32_t index);
        int32_t FirstTabStop() const { return m_overflow ? 0 : 1; }

        mux::runtime::tracker_ref<Controls::ItemsSourceView> m_source{ tracking };
        mux::runtime::tracker_ref<Repeater> m_repeater{ tracking };
        mux::runtime::tracker_ref<Controls::Flyout> m_flyout{ tracking };
        mux::runtime::tracker_ref<Object> m_placeholder{ tracking };
        Controls::ItemsSourceView::CollectionChanged_revoker m_changed;
        Repeater::ElementPrepared_revoker m_prepared, m_dropdownPrepared;
        Repeater::ElementIndexChanged_revoker m_indexChanged, m_dropdownIndexChanged;
        Repeater::ElementClearing_revoker m_clearing;
        int32_t m_first{ 1 }, m_focused{ 1 };
        bool m_overflow{}, m_listening{};
    };
}
