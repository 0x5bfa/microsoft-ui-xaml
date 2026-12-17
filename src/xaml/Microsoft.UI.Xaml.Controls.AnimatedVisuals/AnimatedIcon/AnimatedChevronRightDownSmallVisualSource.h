// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnimatedVisuals.AnimatedChevronRightDownSmallVisualSource.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedSource.h"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    struct AnimatedChevronRightDownSmallVisualSource : mux::animated::Source<AnimatedChevronRightDownSmallVisualSourceT<AnimatedChevronRightDownSmallVisualSource>>
    {
        AnimatedChevronRightDownSmallVisualSource();
        mux::animated::Animated TryCreateAnimatedVisual(mux::animated::Compositor const&,
            winrt::Windows::Foundation::IInspectable&);
        mux::animated::Markers Markers();
    };
}
