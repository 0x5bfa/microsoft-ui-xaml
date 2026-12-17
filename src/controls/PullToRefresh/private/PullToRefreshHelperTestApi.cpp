// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.PullToRefreshHelperTestApi.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    Xaml::Controls::RefreshInteractionRatioChangedEventArgs PullToRefreshHelperTestApi::CreateRefreshInteractionRatioChangedEventArgsInstance(double value)
        {
            return make<Xaml::Controls::implementation::RefreshInteractionRatioChangedEventArgs>(value);
        }

    Xaml::Controls::RefreshStateChangedEventArgs PullToRefreshHelperTestApi::CreateRefreshStateChangedEventArgsInstance(
            Xaml::Controls::RefreshVisualizerState const& oldValue, Xaml::Controls::RefreshVisualizerState const& newValue)
        {
            return make<Xaml::Controls::implementation::RefreshStateChangedEventArgs>(oldValue, newValue);
        }

    Xaml::Controls::RefreshRequestedEventArgs PullToRefreshHelperTestApi::CreateRefreshRequestedEventArgsInstance(winrt::Windows::Foundation::Deferral const& handler)
        {
            return make<Xaml::Controls::implementation::RefreshRequestedEventArgs>(handler);
        }
}
