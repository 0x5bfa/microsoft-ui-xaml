// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationViewItemHeader.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationViewItemHeader : generated::NavigationViewItemHeaderT<NavigationViewItemHeader>
    {
        NavigationViewItemHeader();
        ~NavigationViewItemHeader();
        Visual default_content() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnApplyTemplate() override;
        void update_state(bool transitions) override;
        void changing_root(bool live) override;
        void prepare() override;

    private:
        void observe();
        void unwatch();
        weak_ref<Controls::NavigationView> navigation;
        weak_ref<Controls::SplitView> split;
        weak_ref<Controls::Grid> header;
        int64_t navOpen{}, navMode{}, navPane{}, splitOpen{}, splitMode{};
        int depth{};
        bool animated{};
    };
}
