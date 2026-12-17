// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONVISUALS)
    mux::animated::Animated AnimatedAcceptVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedAcceptVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedAcceptVisualSource::Markers()
    {
        return mux::animated::AnimatedAcceptVisualSource_Markers();
    }
#else
#include "Controls.AnimatedVisuals.AnimatedAcceptVisualSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    AnimatedAcceptVisualSource::AnimatedAcceptVisualSource() : Source({ 0xFF, 0x00, 0x00, 0x00 }) {}
}
#endif
