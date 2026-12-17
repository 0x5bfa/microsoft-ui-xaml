// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TextControlCuttingToClipboardEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool TextControlCuttingToClipboardEventArgs::Handled() const { return flag; }

    void TextControlCuttingToClipboardEventArgs::Handled(bool value) { flag = value; }
}
