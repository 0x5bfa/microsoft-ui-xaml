// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.FlyoutBaseClosingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct FlyoutBaseClosingEventArgs : FlyoutBaseClosingEventArgsT<FlyoutBaseClosingEventArgs>
    {
        bool Cancel() const { return cancel; }
        void Cancel(bool value) { cancel = value; }
    private:
        bool cancel{};
    };
}
