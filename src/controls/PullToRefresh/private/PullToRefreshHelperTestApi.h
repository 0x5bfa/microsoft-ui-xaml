// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.PullToRefreshHelperTestApi.g.h"
#include "controls/PullToRefresh/RefreshInteractionRatioChangedEventArgs.h"
#include "controls/PullToRefresh/RefreshStateChangedEventArgs.h"
#include "controls/PullToRefresh/RefreshRequestedEventArgs.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct PullToRefreshHelperTestApi : PullToRefreshHelperTestApiT<PullToRefreshHelperTestApi>
    {
        static Xaml::Controls::RefreshInteractionRatioChangedEventArgs CreateRefreshInteractionRatioChangedEventArgsInstance(double value);

        static Xaml::Controls::RefreshStateChangedEventArgs CreateRefreshStateChangedEventArgsInstance(
            Xaml::Controls::RefreshVisualizerState const& oldValue, Xaml::Controls::RefreshVisualizerState const& newValue);

        static Xaml::Controls::RefreshRequestedEventArgs CreateRefreshRequestedEventArgsInstance(winrt::Windows::Foundation::Deferral const& handler);
    };
}
