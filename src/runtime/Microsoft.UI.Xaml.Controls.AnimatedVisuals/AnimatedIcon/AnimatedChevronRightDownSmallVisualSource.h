// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnimatedVisuals.AnimatedChevronRightDownSmallVisualSource.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedSource.h"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    struct AnimatedChevronRightDownSmallVisualSource : mux::animated::Source<AnimatedChevronRightDownSmallVisualSourceT<AnimatedChevronRightDownSmallVisualSource>>
    {
        AnimatedChevronRightDownSmallVisualSource() : Source({ 0xFF, 0x06, 0x08, 0x08 }) {}
        mux::animated::Animated TryCreateAnimatedVisual(mux::animated::Compositor const&,
            winrt::Windows::Foundation::IInspectable&);
        mux::animated::Markers Markers();
    };
}
