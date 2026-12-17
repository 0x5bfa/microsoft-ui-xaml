// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.DragItemsCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    DragItemsCompletedEventArgs::DragItemsCompletedEventArgs(View const& values, Operation operation) : result(operation) { items.set(values); }

    DragItemsCompletedEventArgs::View DragItemsCompletedEventArgs::Items() { return items.get(); }

    DragItemsCompletedEventArgs::Operation DragItemsCompletedEventArgs::DropResult() const { return result; }
}
