// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarToolButton.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/InkToolbarToolButtonAutomationPeer/InkToolbarToolButtonAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarEraserButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarCustomToolButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarCustomPenButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonFlyout.h"
#include "xaml/Microsoft.UI.Xaml/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonGlyph.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InkToolbarToolButton::InkToolbarToolButton()
    {
        // UWP InitializeImpl: create an attached Flyout for this tool's L3 (pen/eraser/stencil config),
        // let it escape XamlIsland bounds, and apply InkToolbarFlyoutStyle if present. RS1 apps kept the
        // AttachedFlyout from generic.xaml; the lift always builds it in code (single generic.xaml style
        // instance would otherwise be shared across all buttons of a type). Done in the ctor here since
        // the RadioButton base is already composed.
        auto flyout = Controls::Flyout{};
        flyout.ShouldConstrainToRootBounds(false);

        // The keyed InkToolbarFlyoutStyle in generic.xaml is not reachable from the button's resources, so
        // apply the equivalent (zero-padding) presenter style in code to match WinUI 2 flyout padding.
        ApplyInkToolbarFlyoutStyle(flyout);

        Controls::Primitives::FlyoutBase::SetAttachedFlyout(this->self().as<Controls::InkToolbarToolButton>(), flyout);
    }

    void InkToolbarToolButton::OnApplyTemplate()
    {
        // Push initial visual states now that the template parts (extension glyph, etc.) exist.
        UpdateStates(false);

        // UWP OnApplyTemplateImpl: set the tooltip + automation name from the leaf's localized tool name.
        // UWP used the non-throwing LOG_IF_FAILED; guard the resource lookup so a failure to load the
        // localized string degrades gracefully (empty name) instead of propagating out of OnApplyTemplate.
        winrt::hstring localizedToolName;
        try
        {
            localizedToolName = GetLocalizedToolName();
        }
        catch (winrt::hresult_error const& e)
        {
            ink::Log(e.code(), L"tool button name lookup");
        }
        if (!localizedToolName.empty())
        {
            Controls::ToolTipService::SetToolTip(this->self().as<Controls::InkToolbarToolButton>(), winrt::box_value(localizedToolName));
            Automation::AutomationProperties::SetName(this->self().as<Controls::InkToolbarToolButton>(), localizedToolName);
        }

        // UWP InkToolbarToolButton also names the attached flyout; without it Narrator announces the
        // flyout as "popup". Guarded like the tool name above.
        winrt::hstring flyoutName;
        try
        {
            flyoutName = GetFlyoutName();
        }
        catch (winrt::hresult_error const& e)
        {
            ink::Log(e.code(), L"tool button flyout name lookup");
        }
        if (!flyoutName.empty())
        {
            if (auto flyout = Controls::Primitives::FlyoutBase::GetAttachedFlyout(this->self().as<Controls::InkToolbarToolButton>()))
            {
                Automation::AutomationProperties::SetName(flyout, flyoutName);
                // A tool's options flyout is not a dialog; as one, Narrator reads its whole content on open.
                Automation::AutomationProperties::SetIsDialog(flyout, false);
            }
        }

        // Run derived-class template work (pen palette, eraser flyout, etc.). See OnApplyTemplateCore.
        OnApplyTemplateCore();
    }

    Automation::Peers::AutomationPeer InkToolbarToolButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::InkToolbarToolButtonAutomationPeer(self().as<Controls::InkToolbarToolButton>());
    }

    void InkToolbarToolButton::OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        // UWP: only IsExtensionGlyphShown drives a state change here.
        if (args.Property() == Controls::InkToolbarToolButton::IsExtensionGlyphShownProperty())
        {
            UpdateStates(true);
        }
    }

    void InkToolbarToolButton::SetButtonDirection(Controls::InkToolbarButtonFlyoutPlacement direction)
    {
        m_direction = direction;
        UpdateStates(false);
    }

    // UWP UpdateStates: extension-glyph visibility state, RTL/LTR state, and flyout-direction state.
    void InkToolbarToolButton::UpdateStates(bool useTransitions)
    {
        const bool isExtensionGlyphShown = IsExtensionGlyphShown();
        Xaml::VisualStateManager::GoToState(
            this->self().as<Controls::InkToolbarToolButton>(), isExtensionGlyphShown ? L"ShowExtensionGlyph" : L"HideExtensionGlyph", useTransitions);

        const bool isRtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        ink::UpdateExtension(GetTemplateChild(L"InkExtension"), IsExtensionGlyphShown(), m_direction, isRtl);
        Xaml::VisualStateManager::GoToState(this->self().as<Controls::InkToolbarToolButton>(), isRtl ? L"RightToLeft" : L"LeftToRight", useTransitions);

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
        Xaml::VisualStateManager::GoToState(this->self().as<Controls::InkToolbarToolButton>(), directionState, useTransitions);
    }

    void InkToolbarToolButton::SetParentInkToolbar(Controls::InkToolbar const& inkToolbar)
    {
        m_parentInkToolbar = winrt::make_weak(inkToolbar);
    }

    Controls::InkToolbar InkToolbarToolButton::GetParentInkToolbar()
    {
        return m_parentInkToolbar.get();
    }

    // L3 = the tool's config flyout (the attached Flyout created above / assigned by the pen buttons).
    // True when this tool opens a dropdown: the eraser only when it has items to show, custom tools/pens only
    // when they supply configuration content, and the built-in pens always. Matches the extension-glyph rule.
    bool InkToolbarToolButton::HasL3()
    {
        if (!Controls::Primitives::FlyoutBase::GetAttachedFlyout(this->self().as<Controls::InkToolbarToolButton>()))
        {
            return false;
        }
        // ToolKind is set by each concrete button's constructor, so it identifies the concrete type. (A
        // try_as on this implementation would query the composed XAML base, not the derived interfaces.)
        switch (ToolKind())
        {
        case Controls::InkToolbarTool::Eraser:
            return static_cast<InkToolbarEraserButton*>(this)->ShouldShowL3();
        case Controls::InkToolbarTool::CustomTool:
            return static_cast<InkToolbarCustomToolButton*>(this)->ConfigurationContent() != nullptr;
        case Controls::InkToolbarTool::CustomPen:
            return static_cast<InkToolbarCustomPenButton*>(this)->ConfigurationContent() != nullptr;
        default:
            return true;
        }
    }

    bool InkToolbarToolButton::IsL3Open()
    {
        if (auto toolbar = GetParentInkToolbar())
        {
            return winrt::get_self<InkToolbar>(toolbar)->IsL3Open(this->self().as<Controls::InkToolbarToolButton>());
        }
        return false;
    }

    void InkToolbarToolButton::OpenL3()
    {
        // Route through the toolbar: it builds the L3 content (pen config / eraser items), applies the
        // flyout placement and registers the open flyout. ShowAttachedFlyout alone would show an empty one.
        if (auto toolbar = GetParentInkToolbar())
        {
            winrt::get_self<InkToolbar>(toolbar)->OpenL3(this->self().as<Controls::InkToolbarToolButton>());
            return;
        }
        Controls::Primitives::FlyoutBase::ShowAttachedFlyout(this->self().as<Controls::InkToolbarToolButton>());
    }

    void InkToolbarToolButton::CloseL3()
    {
        if (auto toolbar = GetParentInkToolbar())
        {
            winrt::get_self<InkToolbar>(toolbar)->CloseL3(this->self().as<Controls::InkToolbarToolButton>());
            return;
        }
        if (auto flyout = Controls::Primitives::FlyoutBase::GetAttachedFlyout(this->self().as<Controls::InkToolbarToolButton>()))
        {
            flyout.Hide();
        }
    }

    void InkToolbarToolButton::replaced(Property const& key, Object const& old, Object const& value)
    {
        RadioButton::replaced(key, old, value);
        if (key.owner == L"Microsoft.UI.Xaml.Controls.InkToolbarToolButton")
            OnPropertyChanged(make<Xaml::implementation::DependencyPropertyChangedEventArgs>(
                ::mux::runtime::property(key), old, value));
    }

    InkToolbarToolButton::Visual InkToolbarToolButton::default_content()
    {
        if (Content()) return ContentControl::default_content();
        wchar_t const* glyph{};
        wchar_t const* fill{};
        switch (ToolKind())
        {
        case InkToolbarTool::BallpointPen: glyph = L"\uE76D"; fill = L"\uE88F"; break;
        case InkToolbarTool::Pencil: glyph = L"\uED63"; fill = L"\uF0C6"; break;
        case InkToolbarTool::Highlighter: glyph = L"\uE7E6"; fill = L"\uE891"; break;
        case InkToolbarTool::Eraser: glyph = L"\uED60"; break;
        default: return ContentControl::default_content();
        }
        auto root = ink::Glyph(glyph, true);
        if (fill)
        {
            auto color = ink::GlyphText(fill);
            color.Name(L"ContentFillGlyph");
            template_binding(color, Controls::TextBlock::ForegroundProperty(), Controls::InkToolbarPenButton::SelectedBrushProperty());
            root.Children().InsertAt(0, color);
        }
        return root;
    }

    Controls::InkToolbarTool InkToolbarToolButton::ToolKind() { return m_toolKind; }

    winrt::hstring InkToolbarToolButton::GetLocalizedToolName() { return {}; }

    winrt::hstring InkToolbarToolButton::GetFlyoutName() { return {}; }

    void InkToolbarToolButton::SetToolKind(Controls::InkToolbarTool kind) { m_toolKind = kind; }

    void InkToolbarToolButton::OnApplyTemplateCore() {}
}
