// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::progress
{
    using CompositionProperties = winrt::Microsoft::UI::Composition::CompositionPropertySet;
    using Animated = winrt::Microsoft::UI::Xaml::Controls::IAnimatedVisual;
    Animated determinate(CompositionProperties const&);
    Animated indeterminate(CompositionProperties const&);
}
