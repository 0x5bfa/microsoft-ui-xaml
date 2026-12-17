// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TabViewTabTearOutWindowRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabViewTabTearOutWindowRequestedEventArgs::TabViewTabTearOutWindowRequestedEventArgs(IInspectable const& value, Xaml::UIElement const& container)
    {
            item.set(value);
            tab.set(container);
        }

    com_array<winrt::Windows::Foundation::IInspectable> TabViewTabTearOutWindowRequestedEventArgs::Items() { return { item.get() }; }

    com_array<Xaml::UIElement> TabViewTabTearOutWindowRequestedEventArgs::Tabs() { return { tab.get() }; }

    UI::WindowId TabViewTabTearOutWindowRequestedEventArgs::NewWindowId() const { return window; }

    void TabViewTabTearOutWindowRequestedEventArgs::NewWindowId(UI::WindowId const& value) { window = value; }
}
