// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SelectorBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SelectorBar : generated::SelectorBarT<SelectorBar>
    {
        using Item = Controls::SelectorBarItem;
        using View = Controls::ItemsView;

        SelectorBar();
        ~SelectorBar();
        Visual default_content() override;
        Xaml::Thickness inset() override { return {}; }
        void OnApplyTemplate() override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        View items_view() { return view.get(); }
    private:
        uint32_t index_of(Item const&);
        void detach();
        void sync_to_view();
        void sync_from_view();
        weak_ref<View> view;
        int64_t selectionToken{}, scrollToken{};
    };
}
