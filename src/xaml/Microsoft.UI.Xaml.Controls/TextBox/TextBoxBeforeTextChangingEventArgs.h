// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextBoxBeforeTextChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextBoxBeforeTextChangingEventArgs : TextBoxBeforeTextChangingEventArgsT<TextBoxBeforeTextChangingEventArgs>
    {
        explicit TextBoxBeforeTextChangingEventArgs(hstring const& text) : text(text) {}
        hstring NewText() const { return text; }
        bool Cancel() const { return flag; }
        void Cancel(bool value) { flag = value; }
    private:
        hstring const text;
        bool flag{};
    };
}
