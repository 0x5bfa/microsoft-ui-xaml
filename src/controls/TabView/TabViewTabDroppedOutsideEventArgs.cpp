// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TabViewTabDroppedOutsideEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabViewTabDroppedOutsideEventArgs::TabViewTabDroppedOutsideEventArgs(IInspectable const& value, Controls::TabViewItem const& container)
    {
            item.set(value);
            tab.set(container);
        }

    winrt::Windows::Foundation::IInspectable TabViewTabDroppedOutsideEventArgs::Item() { return item.get(); }

    Controls::TabViewItem TabViewTabDroppedOutsideEventArgs::Tab() { return tab.get(); }
}
