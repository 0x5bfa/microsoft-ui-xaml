// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TreeViewCollapsedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TreeViewCollapsedEventArgs::TreeViewCollapsedEventArgs(Controls::TreeViewNode const& value) { node.set(value); }

    Controls::TreeViewNode TreeViewCollapsedEventArgs::Node() { return node.get(); }

    winrt::Windows::Foundation::IInspectable TreeViewCollapsedEventArgs::Item() { return Node().Content(); }
}
