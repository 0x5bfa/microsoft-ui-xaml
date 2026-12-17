// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextBoxTextChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextBoxTextChangingEventArgs : TextBoxTextChangingEventArgsT<TextBoxTextChangingEventArgs>
    {
        explicit TextBoxTextChangingEventArgs(bool changing);
        bool IsContentChanging() const;
    private:
        bool const changing;
    };
}
