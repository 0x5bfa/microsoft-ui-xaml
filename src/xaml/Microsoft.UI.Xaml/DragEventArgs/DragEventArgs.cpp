// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DragEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool DragEventArgs::Handled() { return handled; }

    void DragEventArgs::Handled(bool value) { handled = value; }

    DragEventArgs::Package DragEventArgs::Data() { return data.get(); }

    void DragEventArgs::Data(Package const& value) { data.set(value); view.set(value ? value.GetView() : nullptr); }

    DragEventArgs::View DragEventArgs::DataView() { return view.get(); }

    Xaml::DragUIOverride DragEventArgs::DragUIOverride() { return visual.get(); }

    DragEventArgs::Flags DragEventArgs::Modifiers() { return flags; }

    DragEventArgs::Operation DragEventArgs::AcceptedOperation() { return accepted; }

    void DragEventArgs::AcceptedOperation(Operation value) { accepted = value; }

    DragEventArgs::Operation DragEventArgs::AllowedOperations() { return allowed; }
}
