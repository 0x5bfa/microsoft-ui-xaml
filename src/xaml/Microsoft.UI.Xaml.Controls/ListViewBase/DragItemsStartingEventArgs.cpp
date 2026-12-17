// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.DragItemsStartingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool DragItemsStartingEventArgs::Cancel() const { return canceled; }

    void DragItemsStartingEventArgs::Cancel(bool value) { canceled = value; }

    DragItemsStartingEventArgs::List DragItemsStartingEventArgs::Items() { return items.get(); }

    DragItemsStartingEventArgs::Package DragItemsStartingEventArgs::Data() { return data.get(); }
}
