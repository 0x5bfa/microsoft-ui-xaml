// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextControlCuttingToClipboardEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextControlCuttingToClipboardEventArgs : TextControlCuttingToClipboardEventArgsT<TextControlCuttingToClipboardEventArgs>
    {
        bool Handled() const;
        void Handled(bool value);
    private:
        bool flag{};
    };
}
