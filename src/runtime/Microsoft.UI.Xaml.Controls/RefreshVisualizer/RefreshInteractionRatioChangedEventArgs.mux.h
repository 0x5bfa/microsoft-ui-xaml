// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RefreshInteractionRatioChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RefreshInteractionRatioChangedEventArgs : RefreshInteractionRatioChangedEventArgsT<RefreshInteractionRatioChangedEventArgs>
    {
        explicit RefreshInteractionRatioChangedEventArgs(double value) : ratio(value) {}
        double InteractionRatio() const { return ratio; }

    private:
        double ratio;
    };
}
