// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ComboBoxTextSubmittedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ComboBoxTextSubmittedEventArgs::ComboBoxTextSubmittedEventArgs(hstring const& text) : submittedText(text) {}

    hstring ComboBoxTextSubmittedEventArgs::Text() const { return submittedText; }

    bool ComboBoxTextSubmittedEventArgs::Handled() const { return handled; }

    void ComboBoxTextSubmittedEventArgs::Handled(bool value) { handled = value; }
}
