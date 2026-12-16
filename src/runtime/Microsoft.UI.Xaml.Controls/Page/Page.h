// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Xaml.Navigation.h>
#include "Controls.Page.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Page : generated::PageT<Page>
    {
        Page();
        using CacheMode = Navigation::NavigationCacheMode;
        CacheMode NavigationCacheMode() { tracking.check_thread(); return cacheMode; }
        void NavigationCacheMode(CacheMode value);
        void prepare_navigation(Controls::Frame const& frame, std::function<void()> evict);

        // The public composable base implementations only check affinity.
        // The frame invokes IPageOverrides on the outer page for each callback.
        void OnNavigatingFrom(Navigation::NavigatingCancelEventArgs const&) { tracking.check_thread(); }
        void OnNavigatedFrom(Navigation::NavigationEventArgs const&) { tracking.check_thread(); }
        void OnNavigatedTo(Navigation::NavigationEventArgs const&) { tracking.check_thread(); }

        Object initial(Property const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Visuals children() override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void context_changed() override;

    private:
        CacheMode cacheMode{ CacheMode::Disabled };
        std::function<void()> evict;
        void validate_swap_chain();
        void focus_content();
    };
}
