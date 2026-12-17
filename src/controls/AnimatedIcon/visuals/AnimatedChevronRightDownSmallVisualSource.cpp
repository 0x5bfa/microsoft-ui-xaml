// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONVISUALS)
    mux::animated::Animated AnimatedChevronRightDownSmallVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedChevronRightDownSmallVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedChevronRightDownSmallVisualSource::Markers()
    {
        return mux::animated::AnimatedChevronRightDownSmallVisualSource_Markers();
    }
#else
#include "Controls.AnimatedVisuals.AnimatedChevronRightDownSmallVisualSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    AnimatedChevronRightDownSmallVisualSource::AnimatedChevronRightDownSmallVisualSource() : Source({ 0xFF, 0x06, 0x08, 0x08 }) {}
}
#endif
