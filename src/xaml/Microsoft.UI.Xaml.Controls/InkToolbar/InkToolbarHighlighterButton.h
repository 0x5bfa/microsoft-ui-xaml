// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarHighlighterButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarHighlighterButton : generated::InkToolbarHighlighterButtonT<InkToolbarHighlighterButton>
    {
        InkToolbarHighlighterButton();

        winrt::hstring GetLocalizedToolName() override;

        winrt::hstring GetFlyoutName() override;

        // UWP InkToolbarHighlighterButton::GetColors: WinUI 2 highlighter palette (6 colors, ARGB).
        std::vector<winrt::Windows::UI::Color> GetColors() override;

        // UWP InkToolbarHighlighterButton::CreateInkDrawingAttributes: wide rectangle tip, translucent.
        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributes() override;
    };
}
