// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RichEditBoxSelectionChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RichEditBoxSelectionChangingEventArgs : RichEditBoxSelectionChangingEventArgsT<RichEditBoxSelectionChangingEventArgs>
    {
        explicit RichEditBoxSelectionChangingEventArgs(int32_t start, int32_t length) : start(start), length(length) {}
        int32_t SelectionStart() const { return start; }
        int32_t SelectionLength() const { return length; }
        bool Cancel() const { return flag; }
        void Cancel(bool value) { flag = value; }
    private:
        int32_t const start;
        int32_t const length;
        bool flag{};
    };
}
