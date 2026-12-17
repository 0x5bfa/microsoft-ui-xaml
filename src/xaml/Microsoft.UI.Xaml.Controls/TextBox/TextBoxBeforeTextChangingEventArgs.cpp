// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TextBoxBeforeTextChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TextBoxBeforeTextChangingEventArgs::TextBoxBeforeTextChangingEventArgs(hstring const& text) : text(text) {}

    hstring TextBoxBeforeTextChangingEventArgs::NewText() const { return text; }

    bool TextBoxBeforeTextChangingEventArgs::Cancel() const { return flag; }

    void TextBoxBeforeTextChangingEventArgs::Cancel(bool value) { flag = value; }
}
