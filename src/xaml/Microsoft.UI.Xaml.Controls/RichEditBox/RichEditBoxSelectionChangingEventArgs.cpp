// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.RichEditBoxSelectionChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    RichEditBoxSelectionChangingEventArgs::RichEditBoxSelectionChangingEventArgs(int32_t start, int32_t length) : start(start), length(length) {}

    int32_t RichEditBoxSelectionChangingEventArgs::SelectionStart() const { return start; }

    int32_t RichEditBoxSelectionChangingEventArgs::SelectionLength() const { return length; }

    bool RichEditBoxSelectionChangingEventArgs::Cancel() const { return flag; }

    void RichEditBoxSelectionChangingEventArgs::Cancel(bool value) { flag = value; }
}
