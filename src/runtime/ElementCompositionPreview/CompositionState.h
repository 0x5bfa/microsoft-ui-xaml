// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    struct LayoutTransition;
    struct Surface;
    struct CompositionState
    {
        using Animation = winrt::Microsoft::UI::Composition::ICompositionAnimationBase;
        using Properties = winrt::Microsoft::UI::Composition::CompositionPropertySet;

        winrt::Microsoft::UI::Composition::Visual child{ nullptr };
        Animation show{ nullptr }, hide{ nullptr };
        Properties scrolling{ nullptr }, pointer{ nullptr };
        bool translating{}, visible{};
        uint64_t revision{};

        std::vector<std::shared_ptr<LayoutTransition>> overlays;
        std::vector<std::weak_ptr<LayoutTransition>> copies, removals;
        std::optional<winrt::Windows::Foundation::Rect> reparent;
        bool redirected();
        void draw_transitions(Surface&, double);
        void connect_transitions(xaml::XamlRoot const&);

        void present(xaml::UIElement const&, bool);
    };
}
