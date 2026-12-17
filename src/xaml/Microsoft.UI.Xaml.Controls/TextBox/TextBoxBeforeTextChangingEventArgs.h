// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextBoxBeforeTextChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextBoxBeforeTextChangingEventArgs : TextBoxBeforeTextChangingEventArgsT<TextBoxBeforeTextChangingEventArgs>
    {
        explicit TextBoxBeforeTextChangingEventArgs(hstring const& text);
        hstring NewText() const;
        bool Cancel() const;
        void Cancel(bool value);
    private:
        hstring const text;
        bool flag{};
    };
}
