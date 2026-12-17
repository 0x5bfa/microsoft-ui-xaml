// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TextControlPasteEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool TextControlPasteEventArgs::Handled() const { return flag; }

    void TextControlPasteEventArgs::Handled(bool value) { flag = value; }
}
