// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextControlPasteEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextControlPasteEventArgs : TextControlPasteEventArgsT<TextControlPasteEventArgs>
    {
        bool Handled() const;
        void Handled(bool value);
    private:
        bool flag{};
    };
}
