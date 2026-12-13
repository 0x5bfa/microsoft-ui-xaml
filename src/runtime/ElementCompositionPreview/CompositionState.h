// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    struct CompositionState
    {
        using Animation = winrt::Microsoft::UI::Composition::ICompositionAnimationBase;
        using Properties = winrt::Microsoft::UI::Composition::CompositionPropertySet;

        winrt::Microsoft::UI::Composition::Visual child{ nullptr };
        Animation show{ nullptr }, hide{ nullptr };
        Properties scrolling{ nullptr }, pointer{ nullptr };
        bool translating{}, visible{};
        uint64_t revision{};

        void present(xaml::UIElement const&, bool);
    };
}
