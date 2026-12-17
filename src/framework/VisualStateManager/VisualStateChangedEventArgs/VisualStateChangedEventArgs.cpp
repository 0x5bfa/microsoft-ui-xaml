// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "VisualStateChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Xaml::VisualState VisualStateChangedEventArgs::OldState() { return previous.get(); }

    Xaml::VisualState VisualStateChangedEventArgs::NewState() { return next.get(); }

    void VisualStateChangedEventArgs::OldState(Xaml::VisualState const& value) { previous.set(value); }

    void VisualStateChangedEventArgs::NewState(Xaml::VisualState const& value) { next.set(value); }

    Controls::Control VisualStateChangedEventArgs::Control() { return owner.get(); }

    void VisualStateChangedEventArgs::Control(Controls::Control const& value) { owner.set(value); }
}
