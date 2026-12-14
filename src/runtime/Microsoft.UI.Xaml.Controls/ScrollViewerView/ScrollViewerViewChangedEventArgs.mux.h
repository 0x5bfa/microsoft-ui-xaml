// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollViewerViewChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollViewerViewChangedEventArgs : ScrollViewerViewChangedEventArgsT<ScrollViewerViewChangedEventArgs>
    {
        explicit ScrollViewerViewChangedEventArgs(bool value = false) : intermediate(value) {}
        bool IsIntermediate() { return intermediate; }

    private:
        bool intermediate;
    };
}
