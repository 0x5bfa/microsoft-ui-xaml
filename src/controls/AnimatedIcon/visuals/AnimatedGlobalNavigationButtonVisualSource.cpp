// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONVISUALS)
    mux::animated::Animated AnimatedGlobalNavigationButtonVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedGlobalNavigationButtonVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedGlobalNavigationButtonVisualSource::Markers()
    {
        return mux::animated::AnimatedGlobalNavigationButtonVisualSource_Markers();
    }
#else
#include "Controls.AnimatedVisuals.AnimatedGlobalNavigationButtonVisualSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    AnimatedGlobalNavigationButtonVisualSource::AnimatedGlobalNavigationButtonVisualSource() : Source({ 0xFF, 0x00, 0x00, 0x00 }) {}
}
#endif
