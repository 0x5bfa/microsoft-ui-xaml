// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.CleanUpVirtualizedItemEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    CleanUpVirtualizedItemEventArgs::CleanUpVirtualizedItemEventArgs(IInspectable const& sender, IInspectable const& item, Xaml::UIElement const& element)
    {
            original.set(sender);
            value.set(item);
            visual.set(element);
        }

    winrt::Windows::Foundation::IInspectable CleanUpVirtualizedItemEventArgs::Value() { return value.get(); }

    Xaml::UIElement CleanUpVirtualizedItemEventArgs::UIElement() { return visual.get(); }

    bool CleanUpVirtualizedItemEventArgs::Cancel() { return cancel; }

    void CleanUpVirtualizedItemEventArgs::Cancel(bool next) { cancel = next; }
}
