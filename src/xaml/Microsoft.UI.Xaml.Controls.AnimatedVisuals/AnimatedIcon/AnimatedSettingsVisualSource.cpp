// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_ICONVISUALS)
    mux::animated::Animated AnimatedSettingsVisualSource::TryCreateAnimatedVisual(
        mux::animated::Compositor const& compositor, winrt::Windows::Foundation::IInspectable& diagnostics)
    {
        return create<mux::animated::AnimatedSettingsVisualSource_AnimatedVisual>(compositor, diagnostics);
    }

    mux::animated::Markers AnimatedSettingsVisualSource::Markers()
    {
        return mux::animated::AnimatedSettingsVisualSource_Markers();
    }
#else
#include "Controls.AnimatedVisuals.AnimatedSettingsVisualSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::AnimatedVisuals::implementation
{
    AnimatedSettingsVisualSource::AnimatedSettingsVisualSource() : Source({ 0xFF, 0x13, 0x17, 0x18 }) {}
}
#endif
