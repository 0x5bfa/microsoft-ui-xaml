// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.FocusedElementRemovedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    FocusedElementRemovedEventArgs::FocusedElementRemovedEventArgs(Target const& old, Target const& proposed)
    {
            previous.set(old);
            next.set(proposed);
        }

    FocusedElementRemovedEventArgs::Target FocusedElementRemovedEventArgs::OldFocusedElement() { return previous.get(); }

    FocusedElementRemovedEventArgs::Target FocusedElementRemovedEventArgs::NewFocusedElement() { return next.get(); }

    void FocusedElementRemovedEventArgs::NewFocusedElement(Target const& value) { next.set(value); }
}
