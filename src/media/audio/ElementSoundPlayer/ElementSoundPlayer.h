// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ElementSoundPlayer.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ElementSoundPlayer : ElementSoundPlayerT<ElementSoundPlayer>
    {
        static double Volume();
        static void Volume(double value);
        static ElementSoundPlayerState State();
        static void State(ElementSoundPlayerState const&);
        static ElementSpatialAudioMode SpatialAudioMode();
        static void SpatialAudioMode(ElementSpatialAudioMode const&);
        static void Play(ElementSoundKind const&);

        static ElementSoundMode effective_mode(Xaml::DependencyObject const&);
        static void request(ElementSoundKind, Xaml::DependencyObject const&);
    };
}
