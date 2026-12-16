// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnimatedVisuals.AnimatedBackVisualSource.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedSource.h"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    struct AnimatedBackVisualSource : mux::animated::Source<AnimatedBackVisualSourceT<AnimatedBackVisualSource>>
    {
        AnimatedBackVisualSource() : Source({ 0xFF, 0x00, 0x00, 0x00 }) {}
        mux::animated::Animated TryCreateAnimatedVisual(mux::animated::Compositor const&,
            winrt::Windows::Foundation::IInspectable&);
        mux::animated::Markers Markers();
    };
}
