// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TabViewExternalTornOutTabsDroppingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabViewExternalTornOutTabsDroppingEventArgs::TabViewExternalTornOutTabsDroppingEventArgs(IInspectable const& value, Xaml::UIElement const& container, int32_t index) : position(index)
        {
            item.set(value);
            tab.set(container);
        }

    com_array<winrt::Windows::Foundation::IInspectable> TabViewExternalTornOutTabsDroppingEventArgs::Items() { return { item.get() }; }

    com_array<Xaml::UIElement> TabViewExternalTornOutTabsDroppingEventArgs::Tabs() { return { tab.get() }; }

    int32_t TabViewExternalTornOutTabsDroppingEventArgs::DropIndex() const { return position; }

    bool TabViewExternalTornOutTabsDroppingEventArgs::AllowDrop() const { return allowed; }

    void TabViewExternalTornOutTabsDroppingEventArgs::AllowDrop(bool value) { allowed = value; }
}
