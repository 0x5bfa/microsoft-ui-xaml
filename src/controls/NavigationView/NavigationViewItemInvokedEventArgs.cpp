// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.NavigationViewItemInvokedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    winrt::Windows::Foundation::IInspectable NavigationViewItemInvokedEventArgs::InvokedItem() { return item.get(); }

    Controls::NavigationViewItemBase NavigationViewItemInvokedEventArgs::InvokedItemContainer() { return container.get(); }

    bool NavigationViewItemInvokedEventArgs::IsSettingsInvoked() { return settings; }

    Media::Animation::NavigationTransitionInfo NavigationViewItemInvokedEventArgs::RecommendedNavigationTransitionInfo() { return transition.get(); }
}
