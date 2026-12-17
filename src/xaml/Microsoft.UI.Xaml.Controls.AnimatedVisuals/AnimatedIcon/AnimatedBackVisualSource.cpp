// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONVISUALS)
    mux::animated::Animated AnimatedBackVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedBackVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedBackVisualSource::Markers()
    {
        return mux::animated::AnimatedBackVisualSource_Markers();
    }
#else
#include "Controls.AnimatedVisuals.AnimatedBackVisualSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    AnimatedBackVisualSource::AnimatedBackVisualSource() : Source({ 0xFF, 0x00, 0x00, 0x00 }) {}
}
#endif
