// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.PullToRefreshHelperTestApi.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RefreshVisualizer/RefreshInteractionRatioChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RefreshVisualizer/RefreshStateChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RefreshVisualizer/RefreshRequestedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct PullToRefreshHelperTestApi : PullToRefreshHelperTestApiT<PullToRefreshHelperTestApi>
    {
        static auto CreateRefreshInteractionRatioChangedEventArgsInstance(double value)
        {
            return make<Xaml::Controls::implementation::RefreshInteractionRatioChangedEventArgs>(value);
        }

        static auto CreateRefreshStateChangedEventArgsInstance(
            Xaml::Controls::RefreshVisualizerState const& oldValue, Xaml::Controls::RefreshVisualizerState const& newValue)
        {
            return make<Xaml::Controls::implementation::RefreshStateChangedEventArgs>(oldValue, newValue);
        }

        static auto CreateRefreshRequestedEventArgsInstance(winrt::Windows::Foundation::Deferral const& handler)
        {
            return make<Xaml::Controls::implementation::RefreshRequestedEventArgs>(handler);
        }
    };
}
