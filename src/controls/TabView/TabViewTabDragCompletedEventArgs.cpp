// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TabViewTabDragCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabViewTabDragCompletedEventArgs::TabViewTabDragCompletedEventArgs(Controls::DragItemsCompletedEventArgs const& source,
            IInspectable const& value, Controls::TabViewItem const& container)
    {
            args.set(source);
            item.set(value);
            tab.set(container);
        }

    winrt::Windows::Foundation::IInspectable TabViewTabDragCompletedEventArgs::Item() { return item.get(); }

    Controls::TabViewItem TabViewTabDragCompletedEventArgs::Tab() { return tab.get(); }

    winrt::Windows::ApplicationModel::DataTransfer::DataPackageOperation TabViewTabDragCompletedEventArgs::DropResult() { return args.get().DropResult(); }
}
