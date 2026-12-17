// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.MonochromaticOverlayPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct MonochromaticOverlayPresenter : generated::MonochromaticOverlayPresenterT<MonochromaticOverlayPresenter>
    {
        void paint(Surface& surface, Rect const& rect, double alpha) override;

    private:
        UI::Composition::CompositionEffectFactory overlayFactory{ nullptr };
        winrt::Windows::UI::Color overlayColor{};
    };
}
