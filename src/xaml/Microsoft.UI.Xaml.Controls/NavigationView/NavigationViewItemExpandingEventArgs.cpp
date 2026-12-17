// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.NavigationViewItemExpandingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NavigationViewItemExpandingEventArgs::NavigationViewItemExpandingEventArgs(Controls::NavigationView const& view, Controls::NavigationViewItemBase const& value)
    {
            owner.set(view);
            container.set(value);
        }

    Controls::NavigationViewItemBase NavigationViewItemExpandingEventArgs::ExpandingItemContainer() { return container.get(); }

    winrt::Windows::Foundation::IInspectable NavigationViewItemExpandingEventArgs::ExpandingItem()
    {
            if (auto value = item.get()) return value;
            if (auto view = owner.get()) item.set(view.MenuItemFromContainer(container.get()));
            return item.get();
        }
}
