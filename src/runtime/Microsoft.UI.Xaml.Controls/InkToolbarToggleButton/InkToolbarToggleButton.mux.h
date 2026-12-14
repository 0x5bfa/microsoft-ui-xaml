// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarToggleButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarToggleButton : generated::InkToolbarToggleButtonT<InkToolbarToggleButton>
    {
        InkToolbarToggleButton() = default;

        // IFrameworkElementOverrides
        Visual default_content() override;
        void OnApplyTemplate() override;

        Controls::InkToolbarToggle ToggleKind() { return m_toggleKind; }

        // Internal (not projected): lets the InkToolbar register a built-in toggle (e.g. the ruler)
        // with a specific ToggleKind so GetToggleButton(kind) can resolve it.
        void SetToggleKind(Controls::InkToolbarToggle value) { m_toggleKind = value; }

        // Update the button orientation based on the preferred flyout direction.
        void SetButtonDirection(Controls::InkToolbarButtonFlyoutPlacement direction);

    protected:
        // Leaf-derived override hook (UWP IToggleButtonDerived::GetLocalizedToggleName): supplies a
        // localized name used for tooltip + automation name. Empty => none. NOTE: per-toggle localized
        // strings are a lifted resource gap (same class of delta as ColorNames) - default empty for now.
        virtual winrt::hstring GetLocalizedToggleName() { return {}; }

    private:
        void UpdateStates(bool useTransitions);

        Controls::InkToolbarToggle m_toggleKind{ Controls::InkToolbarToggle::Custom };
        Controls::InkToolbarButtonFlyoutPlacement m_direction{ Controls::InkToolbarButtonFlyoutPlacement::Auto };
    };
}
