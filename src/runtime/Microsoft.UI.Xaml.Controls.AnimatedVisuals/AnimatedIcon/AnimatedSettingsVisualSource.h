// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnimatedVisuals.AnimatedSettingsVisualSource.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls.AnimatedVisuals/AnimatedIcon/AnimatedSource.h"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    struct AnimatedSettingsVisualSource : mux::animated::Source<AnimatedSettingsVisualSourceT<AnimatedSettingsVisualSource>>
    {
        AnimatedSettingsVisualSource() : Source({ 0xFF, 0x13, 0x17, 0x18 }) {}
        mux::animated::Animated TryCreateAnimatedVisual(mux::animated::Compositor const&,
            winrt::Windows::Foundation::IInspectable&);
        mux::animated::Markers Markers();
    };
}
