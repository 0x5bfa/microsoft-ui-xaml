// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONVISUALS)
    mux::animated::Animated AnimatedChevronUpDownSmallVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedChevronUpDownSmallVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedChevronUpDownSmallVisualSource::Markers()
    {
        return mux::animated::AnimatedChevronUpDownSmallVisualSource_Markers();
    }
#else
#include "Controls.AnimatedVisuals.AnimatedChevronUpDownSmallVisualSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    AnimatedChevronUpDownSmallVisualSource::AnimatedChevronUpDownSmallVisualSource() : Source({ 0xFF, 0x00, 0x00, 0x00 }) {}
}
#endif
