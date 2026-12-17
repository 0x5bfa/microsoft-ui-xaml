// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TabViewTabDragStartingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabViewTabDragStartingEventArgs::TabViewTabDragStartingEventArgs(Controls::DragItemsStartingEventArgs const& source,
            IInspectable const& value, Controls::TabViewItem const& container)
    {
            args.set(source);
            item.set(value);
            tab.set(container);
        }

    winrt::Windows::Foundation::IInspectable TabViewTabDragStartingEventArgs::Item() { return item.get(); }

    Controls::TabViewItem TabViewTabDragStartingEventArgs::Tab() { return tab.get(); }

    bool TabViewTabDragStartingEventArgs::Cancel() { return args.get().Cancel(); }

    void TabViewTabDragStartingEventArgs::Cancel(bool value) { args.get().Cancel(value); }

    winrt::Windows::ApplicationModel::DataTransfer::DataPackage TabViewTabDragStartingEventArgs::Data() { return args.get().Data(); }
}
