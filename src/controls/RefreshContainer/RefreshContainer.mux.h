// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Private.Controls.h>
#include "Controls.RefreshContainer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RefreshContainer : generated::RefreshContainerT<RefreshContainer, UI::Private::Controls::IRefreshContainerPrivate>
    {
        using Adapter = UI::Private::Controls::IRefreshInfoProviderAdapter;
        using Provider = UI::Private::Controls::IRefreshInfoProvider;
        using PrivateVisualizer = UI::Private::Controls::IRefreshVisualizerPrivate;
        using Direction = Controls::RefreshPullDirection;

        RefreshContainer();
        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void RequestRefresh();
        Adapter RefreshInfoProviderAdapter() { return adapter.get(); }
        void RefreshInfoProviderAdapter(Adapter const&);
        static Direction DefaultPullDirection() { return Direction::TopToBottom; }

    private:
        void attach_visualizer();
        void configure_direction();
        void reset_adapter();
        void adapt();
        void refresh_requested(Controls::RefreshRequestedEventArgs const&);
        static constexpr double pullSize = 100;
        bool defaultAdapter{ true };
        weak_ref<Controls::RefreshVisualizer> defaultVisualizer;
        weak_ref<Controls::Panel> templateRoot, presenter;
        mux::runtime::tracker_ref<Adapter> adapter{ tracking };
        Controls::RefreshVisualizer::RefreshRequested_revoker requested;
        Xaml::FrameworkElement::SizeChanged_revoker visualizerSize, rootSize;
    };
}
