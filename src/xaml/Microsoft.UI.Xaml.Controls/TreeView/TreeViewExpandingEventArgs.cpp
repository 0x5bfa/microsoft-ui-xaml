// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TreeViewExpandingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TreeViewExpandingEventArgs::TreeViewExpandingEventArgs(Controls::TreeViewNode const& value) { node.set(value); }

    Controls::TreeViewNode TreeViewExpandingEventArgs::Node() { return node.get(); }

    winrt::Windows::Foundation::IInspectable TreeViewExpandingEventArgs::Item() { return Node().Content(); }
}
