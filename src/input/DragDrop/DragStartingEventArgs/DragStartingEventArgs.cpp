// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DragStartingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool DragStartingEventArgs::Cancel() { return cancel; }

    void DragStartingEventArgs::Cancel(bool value) { cancel = value; }

    DragStartingEventArgs::Package DragStartingEventArgs::Data() { return data.get(); }

    Xaml::DragUI DragStartingEventArgs::DragUI() { return visual.get(); }

    DragStartingEventArgs::Operation DragStartingEventArgs::AllowedOperations() { return allowed; }

    void DragStartingEventArgs::AllowedOperations(Operation value) { allowed = value; }
}
