// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TreeViewDragItemsStartingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TreeViewDragItemsStartingEventArgs::TreeViewDragItemsStartingEventArgs(Controls::DragItemsStartingEventArgs const& value) { args.set(value); }

    bool TreeViewDragItemsStartingEventArgs::Cancel() { return args.get().Cancel(); }

    void TreeViewDragItemsStartingEventArgs::Cancel(bool value) { args.get().Cancel(value); }

    winrt::Windows::ApplicationModel::DataTransfer::DataPackage TreeViewDragItemsStartingEventArgs::Data() { return args.get().Data(); }

    winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Foundation::IInspectable> TreeViewDragItemsStartingEventArgs::Items() { return args.get().Items(); }
}
