// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.FocusManagerGotFocusEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    FocusManagerGotFocusEventArgs::FocusManagerGotFocusEventArgs(Xaml::DependencyObject const& value, guid id) : correlation(id) { element.set(value); }

    Xaml::DependencyObject FocusManagerGotFocusEventArgs::NewFocusedElement() { return element.get(); }

    guid FocusManagerGotFocusEventArgs::CorrelationId() { return correlation; }
}
