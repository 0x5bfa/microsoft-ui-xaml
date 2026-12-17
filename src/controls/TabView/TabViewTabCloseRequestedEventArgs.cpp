// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TabViewTabCloseRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabViewTabCloseRequestedEventArgs::TabViewTabCloseRequestedEventArgs(IInspectable const& value, Controls::TabViewItem const& container)
    {
            item.set(value);
            tab.set(container);
        }

    winrt::Windows::Foundation::IInspectable TabViewTabCloseRequestedEventArgs::Item() { return item.get(); }

    Controls::TabViewItem TabViewTabCloseRequestedEventArgs::Tab() { return tab.get(); }
}
