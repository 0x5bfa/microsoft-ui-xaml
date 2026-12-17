// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.FocusManagerLostFocusEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    FocusManagerLostFocusEventArgs::FocusManagerLostFocusEventArgs(Xaml::DependencyObject const& value, guid id) : correlation(id) { element.set(value); }

    Xaml::DependencyObject FocusManagerLostFocusEventArgs::OldFocusedElement() { return element.get(); }

    guid FocusManagerLostFocusEventArgs::CorrelationId() { return correlation; }
}
