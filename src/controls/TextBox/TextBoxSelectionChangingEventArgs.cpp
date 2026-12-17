// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TextBoxSelectionChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TextBoxSelectionChangingEventArgs::TextBoxSelectionChangingEventArgs(int32_t start, int32_t length) : start(start), length(length) {}

    int32_t TextBoxSelectionChangingEventArgs::SelectionStart() const { return start; }

    int32_t TextBoxSelectionChangingEventArgs::SelectionLength() const { return length; }

    bool TextBoxSelectionChangingEventArgs::Cancel() const { return flag; }

    void TextBoxSelectionChangingEventArgs::Cancel(bool value) { flag = value; }
}
