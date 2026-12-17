// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TextBoxTextChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TextBoxTextChangingEventArgs::TextBoxTextChangingEventArgs(bool changing) : changing(changing) {}

    bool TextBoxTextChangingEventArgs::IsContentChanging() const { return changing; }
}
