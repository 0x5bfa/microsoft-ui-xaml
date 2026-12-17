// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.NavigationViewSelectionChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    winrt::Windows::Foundation::IInspectable NavigationViewSelectionChangedEventArgs::SelectedItem() { return item.get(); }

    Controls::NavigationViewItemBase NavigationViewSelectionChangedEventArgs::SelectedItemContainer() { return container.get(); }

    bool NavigationViewSelectionChangedEventArgs::IsSettingsSelected() { return settings; }

    Media::Animation::NavigationTransitionInfo NavigationViewSelectionChangedEventArgs::RecommendedNavigationTransitionInfo() { return transition.get(); }
}
