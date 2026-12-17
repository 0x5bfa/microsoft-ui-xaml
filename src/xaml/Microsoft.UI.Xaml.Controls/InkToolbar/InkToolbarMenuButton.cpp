// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarMenuButton.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/InkToolbarMenuButtonAutomationPeer/InkToolbarMenuButtonAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonFlyout.h"
#include "xaml/Microsoft.UI.Xaml/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonGlyph.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InkToolbarMenuButton::InkToolbarMenuButton()
    {
        // UWP InitializeImpl: create an attached Flyout for this menu's L3 (stencil/eraser config), let it
        // escape XamlIsland bounds, and apply InkToolbarFlyoutStyle if present. Built in code (not from
        // generic.xaml) so each button gets its own flyout instance. See InkToolbarToolButton ctor.
        auto flyout = Controls::Flyout{};
        flyout.ShouldConstrainToRootBounds(false);

        // The keyed InkToolbarFlyoutStyle in generic.xaml is not reachable from the button's resources, so
        // apply the equivalent (zero-padding) presenter style in code to match WinUI 2 flyout padding.
        ApplyInkToolbarFlyoutStyle(flyout);

        Controls::Primitives::FlyoutBase::SetAttachedFlyout(this->self().as<Controls::InkToolbarMenuButton>(), flyout);
    }

    void InkToolbarMenuButton::OnApplyTemplate()
    {
        // Configure the toggle button to be tri-state (unchecked / checked / indeterminate).
        IsThreeState(true);

        // The extension glyph may have been set before we got here, so update visual state now. Also
        // ensures RTL/LTR is set up correctly (no notification when FlowDirection takes its initial value).
        UpdateStates(false);

        UpdateMenuButtonToolTip();

        // Set the flyout name for automation.
        auto flyoutName = GetFlyoutName();
        if (!flyoutName.empty())
        {
            if (auto flyout = Controls::Primitives::FlyoutBase::GetAttachedFlyout(this->self().as<Controls::InkToolbarMenuButton>()))
            {
                Automation::AutomationProperties::SetName(flyout, flyoutName);
                // The measuring-tools list is not a dialog; as one, Narrator reads its whole content on open.
                Automation::AutomationProperties::SetIsDialog(flyout, false);
            }
        }

        // Run derived-class template work (stencil glyph, etc.). See OnApplyTemplateCore.
        OnApplyTemplateCore();
    }

    // The toolbar decides the tri-state transition in the Click handler.
    void InkToolbarMenuButton::invoke()
    {
        if (enabled()) Primitives::implementation::ButtonBase::invoke();
    }

    Automation::Peers::AutomationPeer InkToolbarMenuButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::InkToolbarMenuButtonAutomationPeer(self().as<Controls::InkToolbarMenuButton>());
    }

    void InkToolbarMenuButton::OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        if (args.Property() == Controls::InkToolbarMenuButton::IsExtensionGlyphShownProperty())
        {
            UpdateStates(true);
        }
    }

    void InkToolbarMenuButton::SetButtonDirection(Controls::InkToolbarButtonFlyoutPlacement direction)
    {
        m_direction = direction;
        UpdateStates(false);
    }

    // UWP UpdateStates: manual Unchecked state, extension-glyph visibility, RTL/LTR, and flyout-direction
    // (with dedicated RTL variants for Left/Right, unlike the tool button which flips the plain states).
    void InkToolbarMenuButton::UpdateStates(bool useTransitions)
    {
        // Manage the Unchecked state manually since ToggleButton doesn't do it for us.
        if (auto isChecked = IsChecked())
        {
            if (!isChecked.Value())
            {
                Xaml::VisualStateManager::GoToState(this->self().as<Controls::InkToolbarMenuButton>(), L"Unchecked", useTransitions);
            }
        }

        Xaml::VisualStateManager::GoToState(
            this->self().as<Controls::InkToolbarMenuButton>(), IsExtensionGlyphShown() ? L"ShowExtensionGlyph" : L"HideExtensionGlyph", useTransitions);

        const bool isRtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        ink::UpdateExtension(GetTemplateChild(L"InkExtension"), IsExtensionGlyphShown(), m_direction, isRtl);
        Xaml::VisualStateManager::GoToState(this->self().as<Controls::InkToolbarMenuButton>(), isRtl ? L"RightToLeft" : L"LeftToRight", useTransitions);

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
            directionState = isRtl ? L"LeftDirectionRTL" : L"LeftDirection";
            break;
        case Controls::InkToolbarButtonFlyoutPlacement::Right:
            directionState = isRtl ? L"RightDirectionRTL" : L"RightDirection";
            break;
        default:
            directionState = L"BottomDirection";
            break;
        }
        Xaml::VisualStateManager::GoToState(this->self().as<Controls::InkToolbarMenuButton>(), directionState, false);
    }

    // UWP: set tooltip and automation name based on a localized name for the tool button.
    void InkToolbarMenuButton::UpdateMenuButtonToolTip()
    {
        // Guard the resource lookup (UWP used the non-throwing LOG_IF_FAILED) so a failure to load the
        // localized string degrades gracefully instead of propagating out of the caller.
        winrt::hstring localizedToolName;
        try
        {
            localizedToolName = GetLocalizedToolName();
        }
        catch (winrt::hresult_error const& e)
        {
            ink::Log(e.code(), L"menu button name lookup");
        }
        if (!localizedToolName.empty())
        {
            Controls::ToolTipService::SetToolTip(this->self().as<Controls::InkToolbarMenuButton>(), winrt::box_value(localizedToolName));
            Automation::AutomationProperties::SetName(this->self().as<Controls::InkToolbarMenuButton>(), localizedToolName);
        }
    }

    void InkToolbarMenuButton::SetParentInkToolbar(Controls::InkToolbar const& inkToolbar)
    {
        m_parentInkToolbar = winrt::make_weak(inkToolbar);
    }

    Controls::InkToolbar InkToolbarMenuButton::GetParentInkToolbar()
    {
        return m_parentInkToolbar.get();
    }

    bool InkToolbarMenuButton::HasL3()
    {
        return Controls::Primitives::FlyoutBase::GetAttachedFlyout(this->self().as<Controls::InkToolbarMenuButton>()) != nullptr;
    }

    bool InkToolbarMenuButton::IsL3Open()
    {
        if (auto toolbar = GetParentInkToolbar())
        {
            return winrt::get_self<InkToolbar>(toolbar)->IsL3Open(this->self().as<Controls::InkToolbarMenuButton>());
        }
        return false;
    }

    void InkToolbarMenuButton::OpenL3()
    {
        // Route through the toolbar so the stencil L3 content is built and the open flyout is tracked.
        if (auto toolbar = GetParentInkToolbar())
        {
            winrt::get_self<InkToolbar>(toolbar)->OpenL3(this->self().as<Controls::InkToolbarMenuButton>());
            return;
        }
        Controls::Primitives::FlyoutBase::ShowAttachedFlyout(this->self().as<Controls::InkToolbarMenuButton>());
    }

    void InkToolbarMenuButton::CloseL3()
    {
        if (auto toolbar = GetParentInkToolbar())
        {
            winrt::get_self<InkToolbar>(toolbar)->CloseL3(this->self().as<Controls::InkToolbarMenuButton>());
            return;
        }
        if (auto flyout = Controls::Primitives::FlyoutBase::GetAttachedFlyout(this->self().as<Controls::InkToolbarMenuButton>()))
        {
            flyout.Hide();
        }
    }

    // A click on an active stencil button that has two stencils opens the dropdown instead of turning the
    // stencil off (UWP pointer behavior, kept). UIA Toggle must change ToggleState, so it sets
    // InkToolbar.IsStencilButtonChecked directly, which shows the last stencil or hides all of them.
    void InkToolbarMenuButton::ToggleFromAutomation(bool turnOn)
    {
        auto toolbar = GetParentInkToolbar();
        if (!toolbar)
        {
            return;
        }
        if (MenuKind() != Controls::InkToolbarMenuKind::Stencil)
        {
            winrt::get_self<InkToolbar>(toolbar)->ExecuteMenuAction(this->self().as<Controls::InkToolbarMenuButton>(), true /* isNormalActivation */);
            return;
        }
        if (!turnOn)
        {
            CloseL3();
        }
        toolbar.IsStencilButtonChecked(turnOn);
    }

    void InkToolbarMenuButton::replaced(Property const& key, Object const& old, Object const& value)
    {
        Primitives::implementation::ToggleButton::replaced(key, old, value);
        if (key.owner == L"Microsoft.UI.Xaml.Controls.InkToolbarMenuButton")
            OnPropertyChanged(make<Xaml::implementation::DependencyPropertyChangedEventArgs>(
                ::mux::runtime::property(key), old, value));
    }

    InkToolbarMenuButton::Visual InkToolbarMenuButton::default_content()
    {
        if (Content()) return ContentControl::default_content();
        return ink::Glyph(L"\uECC6", true);
    }

    void InkToolbarMenuButton::OnApplyTemplateCore() {}

    Controls::InkToolbarMenuKind InkToolbarMenuButton::MenuKind() { return m_menuKind; }

    winrt::hstring InkToolbarMenuButton::GetPersistentToolName() { return {}; }

    void InkToolbarMenuButton::SetMenuKind(Controls::InkToolbarMenuKind value) { m_menuKind = value; }

    winrt::hstring InkToolbarMenuButton::GetLocalizedToolName() { return {}; }

    winrt::hstring InkToolbarMenuButton::GetFlyoutName() { return {}; }
}
