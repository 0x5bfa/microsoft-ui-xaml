// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TabViewTabTearOutRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabViewTabTearOutRequestedEventArgs::TabViewTabTearOutRequestedEventArgs(IInspectable const& value, Xaml::UIElement const& container, UI::WindowId id) : window(id)
        {
            item.set(value);
            tab.set(container);
        }

    com_array<winrt::Windows::Foundation::IInspectable> TabViewTabTearOutRequestedEventArgs::Items() { return { item.get() }; }

    com_array<Xaml::UIElement> TabViewTabTearOutRequestedEventArgs::Tabs() { return { tab.get() }; }

    UI::WindowId TabViewTabTearOutRequestedEventArgs::NewWindowId() const { return window; }
}
