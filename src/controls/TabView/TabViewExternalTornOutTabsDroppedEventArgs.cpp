// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TabViewExternalTornOutTabsDroppedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabViewExternalTornOutTabsDroppedEventArgs::TabViewExternalTornOutTabsDroppedEventArgs(IInspectable const& value, Xaml::UIElement const& container, int32_t index) : position(index)
        {
            item.set(value);
            tab.set(container);
        }

    com_array<winrt::Windows::Foundation::IInspectable> TabViewExternalTornOutTabsDroppedEventArgs::Items() { return { item.get() }; }

    com_array<Xaml::UIElement> TabViewExternalTornOutTabsDroppedEventArgs::Tabs() { return { tab.get() }; }

    int32_t TabViewExternalTornOutTabsDroppedEventArgs::DropIndex() const { return position; }
}
