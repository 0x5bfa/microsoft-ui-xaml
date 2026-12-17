// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarToggleButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonGlyph.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void InkToolbarToggleButton::OnApplyTemplate()
    {
        // Ensure RTL/LTR + direction states are set up now that the template parts exist (we don't get a
        // notification when FlowDirection is set to its initial value).
        UpdateStates(false);

        // Set tooltip and automation name based on a localized name for the toggle button.
        auto localizedToggleName = GetLocalizedToggleName();
        if (!localizedToggleName.empty())
        {
            Controls::ToolTipService::SetToolTip(this->self().as<Controls::InkToolbarToggleButton>(), winrt::box_value(localizedToggleName));
            Automation::AutomationProperties::SetName(this->self().as<Controls::InkToolbarToggleButton>(), localizedToggleName);
        }
    }

    void InkToolbarToggleButton::SetButtonDirection(Controls::InkToolbarButtonFlyoutPlacement direction)
    {
        m_direction = direction;
        UpdateStates(false);
    }

    // UWP UpdateStates: RTL/LTR state and flyout-direction state (no extension glyph on a toggle).
    void InkToolbarToggleButton::UpdateStates(bool useTransitions)
    {
        const bool isRtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        Xaml::VisualStateManager::GoToState(this->self().as<Controls::InkToolbarToggleButton>(), isRtl ? L"RightToLeft" : L"LeftToRight", useTransitions);

        winrt::hstring directionState;
        switch (m_direction)
        {
        case Controls::InkToolbarButtonFlyoutPlacement::Auto:
        case Controls::InkToolbarButtonFlyoutPlacement::Bottom:
            directionState = L"BottomDirection";
            break;
        case Controls::InkToolbarButtonFlyoutPlacement::Top:
            directionState = L"TopDirection";
            break;
        case Controls::InkToolbarButtonFlyoutPlacement::Left:
            directionState = isRtl ? L"RightDirection" : L"LeftDirection";
            break;
        case Controls::InkToolbarButtonFlyoutPlacement::Right:
            directionState = isRtl ? L"LeftDirection" : L"RightDirection";
            break;
        default:
            directionState = L"BottomDirection";
            break;
        }
        Xaml::VisualStateManager::GoToState(this->self().as<Controls::InkToolbarToggleButton>(), directionState, useTransitions);
    }
    InkToolbarToggleButton::Visual InkToolbarToggleButton::default_content()
    {
        if (Content() || ToggleKind() == InkToolbarToggle::Custom) return ContentControl::default_content();
        return ink::Glyph(L"\uECC6");
    }

    Controls::InkToolbarToggle InkToolbarToggleButton::ToggleKind() { return m_toggleKind; }

    void InkToolbarToggleButton::SetToggleKind(Controls::InkToolbarToggle value) { m_toggleKind = value; }

    winrt::hstring InkToolbarToggleButton::GetLocalizedToggleName() { return {}; }
}
