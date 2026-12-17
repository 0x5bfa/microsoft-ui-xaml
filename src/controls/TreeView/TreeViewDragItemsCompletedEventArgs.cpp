// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TreeViewDragItemsCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TreeViewDragItemsCompletedEventArgs::TreeViewDragItemsCompletedEventArgs(Controls::DragItemsCompletedEventArgs const& value, IInspectable const& newParent)
    {
            args.set(value);
            parent.set(newParent);
        }

    winrt::Windows::Foundation::IInspectable TreeViewDragItemsCompletedEventArgs::NewParentItem() { return parent.get(); }

    winrt::Windows::ApplicationModel::DataTransfer::DataPackageOperation TreeViewDragItemsCompletedEventArgs::DropResult() { return args.get().DropResult(); }

    winrt::Windows::Foundation::Collections::IVectorView<winrt::Windows::Foundation::IInspectable> TreeViewDragItemsCompletedEventArgs::Items() { return args.get().Items(); }
}
