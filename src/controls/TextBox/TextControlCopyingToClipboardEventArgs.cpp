// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TextControlCopyingToClipboardEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool TextControlCopyingToClipboardEventArgs::Handled() const { return flag; }

    void TextControlCopyingToClipboardEventArgs::Handled(bool value) { flag = value; }
}
