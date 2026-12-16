// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SplitViewPaneClosingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SplitViewPaneClosingEventArgs : SplitViewPaneClosingEventArgsT<SplitViewPaneClosingEventArgs>
    {
        bool Cancel() const { return cancelled; }
        void Cancel(bool value) { cancelled = value; }

    private:
        bool cancelled{};
    };
}
