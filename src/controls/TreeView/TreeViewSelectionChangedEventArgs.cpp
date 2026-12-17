// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TreeViewSelectionChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TreeViewSelectionChangedEventArgs::TreeViewSelectionChangedEventArgs(Vector const& additions, Vector const& removals)
    {
            added.set(additions);
            removed.set(removals);
        }

    TreeViewSelectionChangedEventArgs::Vector TreeViewSelectionChangedEventArgs::AddedItems() { return added.get(); }

    TreeViewSelectionChangedEventArgs::Vector TreeViewSelectionChangedEventArgs::RemovedItems() { return removed.get(); }
}
