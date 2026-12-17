// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RichEditBoxTextChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RichEditBoxTextChangingEventArgs : RichEditBoxTextChangingEventArgsT<RichEditBoxTextChangingEventArgs>
    {
        explicit RichEditBoxTextChangingEventArgs(bool changing) : changing(changing) {}
        bool IsContentChanging() const { return changing; }
    private:
        bool const changing;
    };
}
