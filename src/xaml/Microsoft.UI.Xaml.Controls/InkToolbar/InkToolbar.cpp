// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonManager.h"
#include "xaml/Microsoft.UI.Xaml/DependencyObjectCollection/DependencyObjectCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarToolButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarPenButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarToggleButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarMenuButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarEraserButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarStencilButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarPenConfigurationControl.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarBallpointPenButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarPencilButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarHighlighterButton.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/InkToolbarAutomationPeer/InkToolbarAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkCanvas/InkCanvas.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkCanvas/InkPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarIsStencilButtonCheckedChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace muxcp = Controls::Primitives;

    InkToolbar::InkToolbar()
    {
        // Apply the control's default style (Style TargetType="InkToolbar" in generic.xaml).
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbar>())));

        // Create the Children collection and observe changes to it.
        auto children = make<Xaml::implementation::DependencyObjectCollection>();
        m_childrenChanged = children.as<winrt::Windows::Foundation::Collections::IObservableVector<Xaml::DependencyObject>>()
            .VectorChanged(auto_revoke, { get_weak(), &InkToolbar::OnChildrenChanged });
        initialize(ChildrenDescriptor, children);

        // InkButtonManager owns the button model; lifetime tied to this container.
        m_buttonManager = std::make_unique<InkButtonManager>(get_weak());

        // Closing the window ends the process without destructing the tree, so ~InkToolbar is not a
        // reliable emit point for the session roll-up. Unloaded is.
        m_unloadedRevoker = element().Unloaded(winrt::auto_revoke,
            [weak = get_weak()](auto const&, auto const&)
            {
                try
                {
                    if (auto live = weak.get()) InkTelemetry::ReportToolbarSessionSummary(live->m_telemetryState);
                }
                catch (...)
                {
                }
            });
    }

    InkToolbar::~InkToolbar()
    {
        // Backstop for the Unloaded flush; summaryReported keeps it to one event. A throw from a
        // destructor during teardown would terminate, so contain it.
        try
        {
            InkTelemetry::ReportToolbarSessionSummary(m_telemetryState);
        }
        catch (...)
        {
        }
    }

    // ---- Auto-population + ordering (faithful port of UWP @1943 / OrderChildren) ----------------

    void InkToolbar::PerformAutoPopulation()
    {
        auto added = m_buttonManager->AutoPopulate(InitialControls());
        for (auto const& child : added)
        {
            ConfigureAddedChild(child);
            // Keep the auto-populated button alive until the panel adopts it.
            // (InkButtonManager stores weak_ref; without this, GetToolButton before layout - or a control
            // with no default style applied - would find the buttons already collected.)
            m_autoPopulatedButtons.push_back(TrackChild(child));
        }
    }

    std::vector<Xaml::UIElement> InkToolbar::OrderChildren()
    {
        std::vector<Xaml::UIElement> orderedChildren;

        // System pens, then app (custom) pens.
        for (auto const& item : m_buttonManager->GetSystemPenButtons()) { orderedChildren.push_back(item.as<Xaml::UIElement>()); }
        for (auto const& item : m_buttonManager->GetCustomPenButtons()) { orderedChildren.push_back(item.as<Xaml::UIElement>()); }

        // Eraser.
        if (auto eraserButton = m_buttonManager->GetEraserButton()) { orderedChildren.push_back(eraserButton.as<Xaml::UIElement>()); }

        // Custom tools.
        for (auto const& item : m_buttonManager->GetCustomToolButtons()) { orderedChildren.push_back(item.as<Xaml::UIElement>()); }

        // Stencil (modern path; RS2 ruler-only path is not used). Only add if a stencil is selectable.
        if (auto stencilButton = m_buttonManager->GetStencilButton())
        {
            if (winrt::get_self<InkToolbarStencilButton>(stencilButton)->NumberOfStencils() > 0)
            {
                orderedChildren.push_back(stencilButton.as<Xaml::UIElement>());
            }
        }

        // Custom toggles.
        for (auto const& item : m_buttonManager->GetCustomToggleButtons()) { orderedChildren.push_back(item.as<Xaml::UIElement>()); }

        return orderedChildren;
    }

    // ---- OnPropertyChanged dispatch (faithful port of UWP @450) ---------------------------------

    void InkToolbar::OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        auto property = args.Property();

        if (property == Controls::InkToolbar::ActiveToolProperty()) { OnActiveToolChanged(args); }
        else if (property == Controls::InkToolbar::InkDrawingAttributesProperty()) { OnInkDrawingAttributesChanged(args); }
        else if (property == Controls::InkToolbar::IsRulerButtonCheckedProperty()) { OnIsRulerButtonCheckedChanged(args); }
        else if (property == Controls::InkToolbar::IsStencilButtonCheckedProperty()) { OnIsStencilButtonCheckedChanged(args); }
        else if (property == Controls::InkToolbar::TargetInkCanvasProperty()) { OnTargetInkCanvasChanged(args); }
        else if (property == Controls::InkToolbar::TargetInkPresenterProperty()) { OnTargetInkPresenterChanged(args); }
        else if (property == Controls::InkToolbar::ButtonFlyoutPlacementProperty()) { OnButtonFlyoutPlacementChanged(args); }
        else if (property == Controls::InkToolbar::OrientationProperty()) { OnOrientationChanged(args); }

    }

    // ---- Static button check helpers (faithful port of UWP @5583-5720) -------------------------

    void InkToolbar::SetButtonCheck(Controls::InkToolbarToolButton const& button, bool check)
    {
        SetButtonCheck(button.as<muxcp::ToggleButton>(), check);
    }

    void InkToolbar::SetButtonCheck(Controls::InkToolbarToggleButton const& button, bool check)
    {
        SetButtonCheck(button.as<muxcp::ToggleButton>(), check);
    }

    // InkToolbarMenuButton is a tri-state toggle button; map the checked-state enum onto IsChecked.
    void InkToolbar::SetButtonCheck(Controls::InkToolbarMenuButton const& button, InkToolbarMenuButtonCheckedState check)
    {
        auto toggleButton = button.as<muxcp::ToggleButton>();

        switch (check)
        {
        case InkToolbarMenuButtonCheckedState::Unchecked:
            SetButtonCheck(toggleButton, false);
            break;
        case InkToolbarMenuButtonCheckedState::Indeterminate:
            toggleButton.IsChecked(nullptr);
            break;
        case InkToolbarMenuButtonCheckedState::Checked:
            SetButtonCheck(toggleButton, true);
            break;
        default:
            throw winrt::hresult_error(E_UNEXPECTED, L"Unexpected InkToolbarMenuButtonCheckedState");
        }
    }

    void InkToolbar::SetButtonCheck(muxcp::ToggleButton const& button, bool check)
    {
        button.IsChecked(check);
    }

    bool InkToolbar::IsButtonChecked(Controls::InkToolbarToolButton const& button)
    {
        return IsButtonChecked(button.as<muxcp::ToggleButton>());
    }

    bool InkToolbar::IsButtonChecked(Controls::InkToolbarToggleButton const& button)
    {
        return IsButtonChecked(button.as<muxcp::ToggleButton>());
    }

    InkToolbarMenuButtonCheckedState InkToolbar::IsButtonChecked(Controls::InkToolbarMenuButton const& button)
    {
        auto isCheckedReference = button.as<muxcp::ToggleButton>().IsChecked();

        if (!isCheckedReference)
        {
            return InkToolbarMenuButtonCheckedState::Indeterminate;
        }

        return isCheckedReference.Value() ? InkToolbarMenuButtonCheckedState::Checked : InkToolbarMenuButtonCheckedState::Unchecked;
    }

    bool InkToolbar::IsButtonChecked(muxcp::ToggleButton const& button)
    {
        auto reference = button.IsChecked();
        return reference && reference.Value();
    }

    // ---- File-local helpers --------------------------------------------------------------------

    namespace
    {
        // Depth-first search of a subtree for the first InkToolbarPenConfigurationControl (a custom pen L3
        // may nest one inside its own content).
        Controls::InkToolbarPenConfigurationControl FindFirstPenConfigurationControl(Xaml::DependencyObject const& root)
        {
            if (!root)
            {
                return nullptr;
            }
            if (auto penL3 = root.try_as<Controls::InkToolbarPenConfigurationControl>())
            {
                return penL3;
            }
            auto visual = root.try_as<Xaml::UIElement>();
            if (!visual) return nullptr;
            for (auto const& child : Xaml::implementation::UIElement::node(visual).children())
            {
                if (auto found = FindFirstPenConfigurationControl(child))
                {
                    return found;
                }
            }
            return nullptr;
        }
    }

    // ---- L3 flyout tracking (faithful port of UWP @2283-2433) -----------------------------------

    void InkToolbar::DismissL3(Controls::InkToolbarPenConfigurationControl const& penL3)
    {
        auto found = std::find_if(m_openFlyouts.cbegin(), m_openFlyouts.cend(),
            [&](OpenFlyout const& flyout) { return flyout.m_penL3 && flyout.m_penL3 == penL3; });

        if (m_openFlyouts.cend() != found)
        {
            found->m_flyout.Hide();
        }
    }

    bool InkToolbar::IsL3Open(Controls::InkToolbarToolButton const& toolButton)
    {
        return std::find_if(m_openFlyouts.cbegin(), m_openFlyouts.cend(),
            [&](OpenFlyout const& flyout) { return flyout.m_toolButton && flyout.m_toolButton == toolButton; }) != m_openFlyouts.cend();
    }

    void InkToolbar::OpenL3(Controls::InkToolbarToolButton const& toolButton)
    {
        // Treat as a right-click action so we get an implicit selection to go with the open.
        ExecuteToolAction(toolButton, false);
    }

    void InkToolbar::CloseL3(Controls::InkToolbarToolButton const& toolButton)
    {
        auto found = std::find_if(m_openFlyouts.cbegin(), m_openFlyouts.cend(),
            [&](OpenFlyout const& flyout) { return flyout.m_toolButton && flyout.m_toolButton == toolButton; });
        if (found != m_openFlyouts.cend())
        {
            found->m_flyout.Hide();
        }
    }

    bool InkToolbar::IsL3Open(Controls::InkToolbarMenuButton const& menuButton)
    {
        return std::find_if(m_openFlyouts.cbegin(), m_openFlyouts.cend(),
            [&](OpenFlyout const& flyout) { return flyout.m_menuButton && flyout.m_menuButton == menuButton; }) != m_openFlyouts.cend();
    }

    void InkToolbar::OpenL3(Controls::InkToolbarMenuButton const& menuButton)
    {
        ExecuteMenuAction(menuButton, false);
    }

    void InkToolbar::CloseL3(Controls::InkToolbarMenuButton const& menuButton)
    {
        auto found = std::find_if(m_openFlyouts.cbegin(), m_openFlyouts.cend(),
            [&](OpenFlyout const& flyout) { return flyout.m_menuButton && flyout.m_menuButton == menuButton; });
        if (found != m_openFlyouts.cend())
        {
            found->m_flyout.Hide();
        }
    }

    // ExecuteToolAction

    void InkToolbar::ExecuteToolAction(Controls::InkToolbarToolButton const& toolButton, bool isNormalActivation)
    {
        // If the active tool changed via left click, set it and we're done. If it changed via right-click,
        // set it and show the flyout. If it didn't change, show the flyout.
        if (toolButton != ActiveTool())
        {
            ActiveTool(toolButton);

            // If the new active tool is the eraser, hide the extension glyph when it has no L3 to show.
            if (auto eraserButton = toolButton.try_as<Controls::InkToolbarEraserButton>())
            {
                if (!winrt::get_self<InkToolbarEraserButton>(eraserButton)->ShouldShowL3())
                {
                    toolButton.IsExtensionGlyphShown(false);
                }
            }

            if (isNormalActivation)
            {
                // Left press changed the active tool; do not open L3.
                return;
            }
        }

        // Already-active tool, or right-press changed the active tool: open the L3.
        auto flyoutBase = Controls::Primitives::FlyoutBase::GetAttachedFlyout(toolButton);
        auto flyout = flyoutBase ? flyoutBase.try_as<Controls::Flyout>() : nullptr;
        if (!flyout)
        {
            return;   // No flyout associated with the button.
        }

        if (auto presenter = GetInkPresenter(); presenter && get_self<implementation::InkPresenter>(presenter)->IsInking())
        {
            return;   // Mid-stroke; don't show L3.
        }

        auto penButton = toolButton.try_as<Controls::InkToolbarPenButton>();
        Controls::InkToolbarPenConfigurationControl penL3{ nullptr };

        if (penButton)
        {
            // Custom pen buttons supply their own configuration content.
            if (auto appPenButton = toolButton.try_as<Controls::InkToolbarCustomPenButton>())
            {
                auto configContent = appPenButton.ConfigurationContent();
                if (configContent)
                {
                    flyout.Content(configContent);
                }
                else
                {
                    return;   // App pen button has no config content; don't open L3.
                }
            }

            auto flyoutContent = flyout.Content();
            Controls::InkToolbarPenConfigurationControl penL3Temp{ nullptr };
            if (flyoutContent)
            {
                penL3Temp = flyoutContent.try_as<Controls::InkToolbarPenConfigurationControl>();
                if (!penL3Temp)
                {
                    penL3Temp = FindFirstPenConfigurationControl(flyoutContent.try_as<Xaml::DependencyObject>());
                }
                if (penL3Temp)
                {
                    penL3 = penL3Temp;
                    winrt::get_self<InkToolbarPenConfigurationControl>(penL3)->SetBindingData(this->self().as<Controls::InkToolbar>(), toolButton);
                }
            }

            if (!toolButton.try_as<Controls::InkToolbarCustomPenButton>() && !penL3Temp)
            {
                // No penL3 found for a system pen; create one.
                penL3 = winrt::make<InkToolbarPenConfigurationControl>();
                flyout.Content(penL3);
                winrt::get_self<InkToolbarPenConfigurationControl>(penL3)->SetBindingData(this->self().as<Controls::InkToolbar>(), toolButton);
            }

            toolButton.IsExtensionGlyphShown(false);
        }
        else
        {
            switch (toolButton.ToolKind())
            {
            case Controls::InkToolbarTool::Eraser:
            {
                auto eraserButton = toolButton.as<Controls::InkToolbarEraserButton>();
                auto eraserImpl = winrt::get_self<InkToolbarEraserButton>(eraserButton);
                if (!eraserImpl->ShouldShowL3())
                {
                    toolButton.IsExtensionGlyphShown(false);
                    return;   // Eraser flyout content is empty; don't open L3.
                }

                eraserImpl->PrepareFlyout();

                // When the eraser L3 opens, one eraser item should be checked.
                eraserImpl->SetL3EraserItemCheck(eraserImpl->SelectedEraser(), true);
                toolButton.IsExtensionGlyphShown(false);
                break;
            }

            case Controls::InkToolbarTool::CustomTool:
            {
                auto customToolButton = toolButton.as<Controls::InkToolbarCustomToolButton>();
                auto configContent = customToolButton.ConfigurationContent();
                if (configContent)
                {
                    flyout.Content(configContent);
                }
                else
                {
                    return;   // Custom tool button has no config content; don't open L3.
                }
                toolButton.IsExtensionGlyphShown(false);
                break;
            }

            default:
                break;
            }
        }

        OpenFlyout openFlyout;
        openFlyout.m_flyout = flyoutBase;
        openFlyout.m_toolButton = toolButton;
        openFlyout.m_penL3 = penL3;

        Controls::Primitives::FlyoutPlacementMode flyoutPlacement;
        switch (ButtonFlyoutPlacement())
        {
        case Controls::InkToolbarButtonFlyoutPlacement::Auto:
        case Controls::InkToolbarButtonFlyoutPlacement::Bottom:
            // Edge-aligned (not centred) so a button near the window's left edge doesn't push the wide
            // pen-config flyout off-screen and clip it; it opens directly under the button instead.
            flyoutPlacement = Controls::Primitives::FlyoutPlacementMode::BottomEdgeAlignedLeft;
            break;
        case Controls::InkToolbarButtonFlyoutPlacement::Top:
            flyoutPlacement = Controls::Primitives::FlyoutPlacementMode::TopEdgeAlignedLeft;
            break;
        case Controls::InkToolbarButtonFlyoutPlacement::Left:
            flyoutPlacement = Controls::Primitives::FlyoutPlacementMode::Left;
            break;
        case Controls::InkToolbarButtonFlyoutPlacement::Right:
            flyoutPlacement = Controls::Primitives::FlyoutPlacementMode::Right;
            break;
        default:
            throw winrt::hresult_invalid_argument(L"ExecuteToolAction: Unexpected InkToolbarButtonFlyoutPlacement");
        }

        flyoutBase.Placement(flyoutPlacement);
        ShowFlyout(openFlyout, toolButton);
    }

    // ---- Stencil kind conversion (faithful port) -----------------------------------------------

    winrt::Windows::UI::Input::Inking::InkPresenterStencilKind InkToolbar::InkToolbarStencilKindToInkPresenterStencilKind(Controls::InkToolbarStencilKind kind)
    {
        switch (kind)
        {
        case Controls::InkToolbarStencilKind::Protractor:
            return winrt::Windows::UI::Input::Inking::InkPresenterStencilKind::Protractor;
        case Controls::InkToolbarStencilKind::Ruler:
        default:
            return winrt::Windows::UI::Input::Inking::InkPresenterStencilKind::Ruler;
        }
    }

    Controls::InkToolbarStencilKind InkToolbar::InkPresenterStencilKindToInkToolbarStencilKind(winrt::Windows::UI::Input::Inking::InkPresenterStencilKind kind)
    {
        switch (kind)
        {
        case winrt::Windows::UI::Input::Inking::InkPresenterStencilKind::Protractor:
            return Controls::InkToolbarStencilKind::Protractor;
        case winrt::Windows::UI::Input::Inking::InkPresenterStencilKind::Ruler:
        default:
            return Controls::InkToolbarStencilKind::Ruler;
        }
    }

    // Which stencil is currently visible on the target InkPresenter (defaults to Ruler).
    winrt::Windows::UI::Input::Inking::InkPresenterStencilKind InkToolbar::GetShowingStencilKind()
    {
        // Read the tracked on-canvas state (UWP walked InkPresenterInternal::GetStencils, which is internal-only).
        if (m_protractorVisible)
        {
            return winrt::Windows::UI::Input::Inking::InkPresenterStencilKind::Protractor;
        }
        return winrt::Windows::UI::Input::Inking::InkPresenterStencilKind::Ruler;
    }

    // ExecuteMenuAction

    void InkToolbar::ExecuteMenuAction(Controls::InkToolbarMenuButton const& menuButton, bool isNormalActivation)
    {
        auto kind = menuButton.MenuKind();

        auto menuAsStencil = menuButton.try_as<Controls::InkToolbarStencilButton>();
        InkToolbarStencilButton* stencilButtonConcrete = menuAsStencil ? winrt::get_self<InkToolbarStencilButton>(menuAsStencil) : nullptr;

        auto menuAsToggle = menuButton.as<muxcp::ToggleButton>();
        bool toggleMode = false;

        if (kind == Controls::InkToolbarMenuKind::Stencil && stencilButtonConcrete)
        {
            toggleMode = (stencilButtonConcrete->NumberOfStencils() == 1);

            if (toggleMode)
            {
                // Enter "toggle" mode: two-state button, no flyout. Manage the checked state ourselves.
                if (!m_configuredStencilButtonIntoToggleMode)
                {
                    m_configuredStencilButtonIntoToggleMode = true;
                    menuAsToggle.IsThreeState(false);
                }

                switch (IsButtonChecked(menuButton))
                {
                case InkToolbarMenuButtonCheckedState::Unchecked:
                    SetButtonCheck(menuButton, InkToolbarMenuButtonCheckedState::Checked);
                    break;
                case InkToolbarMenuButtonCheckedState::Checked:
                    SetButtonCheck(menuButton, InkToolbarMenuButtonCheckedState::Unchecked);
                    break;
                default:
                    break;
                }

                menuButton.IsExtensionGlyphShown(false);   // Always hide the extension glyph in toggle mode.
                return;
            }
            else
            {
                // Turn off toggle mode.
                m_configuredStencilButtonIntoToggleMode = false;
                menuAsToggle.IsThreeState(true);
            }
        }

        if (InkToolbarMenuButtonCheckedState::Unchecked == IsButtonChecked(menuButton))
        {
            SetButtonCheck(menuButton, InkToolbarMenuButtonCheckedState::Checked);

            if (kind == Controls::InkToolbarMenuKind::Stencil)
            {
                menuButton.IsExtensionGlyphShown(!toggleMode);
            }

            if (isNormalActivation)
            {
                return;   // Left press selected the menu button; don't open L3.
            }
        }

        // Already-active menu button, or right-press selected it: open the L3.
        auto flyoutBase = Controls::Primitives::FlyoutBase::GetAttachedFlyout(menuButton);
        auto flyout = flyoutBase ? flyoutBase.try_as<Controls::Flyout>() : nullptr;
        if (!flyout)
        {
            return;
        }

        if (auto presenter = GetInkPresenter(); presenter && get_self<implementation::InkPresenter>(presenter)->IsInking())
        {
            return;
        }

        switch (kind)
        {
        case Controls::InkToolbarMenuKind::Stencil:
            stencilButtonConcrete->PrepareFlyout();

            // When the L3 opens, check the item for the currently-visible stencil.
            stencilButtonConcrete->SetL3StencilItemCheck(InkPresenterStencilKindToInkToolbarStencilKind(GetShowingStencilKind()), true);
            menuButton.IsExtensionGlyphShown(false);
            break;

        default:
            throw winrt::hresult_invalid_argument(L"ExecuteMenuAction: Unexpected menu button kind");
        }

        OpenFlyout openFlyout;
        openFlyout.m_flyout = flyoutBase;
        openFlyout.m_menuButton = menuButton;

        ShowFlyout(openFlyout, menuButton);
    }

    // ExecuteToggleAction

    void InkToolbar::ExecuteToggleAction(Controls::InkToolbarToggleButton const& button)
    {
        if (button.ToggleKind() == Controls::InkToolbarToggle::Ruler)
        {
            IsRulerButtonChecked(IsButtonChecked(button));
        }
    }

    // ---- Projected query methods (delegate to InkButtonManager) ------------------------------------

    Controls::InkToolbarToolButton InkToolbar::GetToolButton(Controls::InkToolbarTool tool)
    {
        return m_buttonManager ? m_buttonManager->GetToolButton(tool) : nullptr;
    }

    Controls::InkToolbarToggleButton InkToolbar::GetToggleButton(Controls::InkToolbarToggle tool)
    {
        return m_buttonManager ? m_buttonManager->GetToggleButton(tool) : nullptr;
    }

    Controls::InkToolbarMenuButton InkToolbar::GetMenuButton(Controls::InkToolbarMenuKind menu)
    {
        return m_buttonManager ? m_buttonManager->GetMenuButton(menu) : nullptr;
    }

    // ---- OnCheckStateChanged (faithful port of UWP @2947; modern path, RS2 quirk = false) -------

    void InkToolbar::OnCheckStateChanged(Xaml::UIElement const& child, bool checked)
    {
        // InkToolbarMenuButton inherits ToggleButton, which does NOT go to the unchecked visual state on its
        // own; do it manually.
        if (auto menuButton = child.try_as<Controls::InkToolbarMenuButton>())
        {
            winrt::get_self<InkToolbarMenuButton>(menuButton)->UpdateStates(false);

            if (auto stencilButton = child.try_as<Controls::InkToolbarStencilButton>())
            {
                IsStencilButtonChecked(checked);
                bool shouldShowExtensionGlyph =
                    (winrt::get_self<InkToolbarStencilButton>(stencilButton)->NumberOfStencils() > 1) && checked;
                menuButton.IsExtensionGlyphShown(shouldShowExtensionGlyph);
            }
        }

        if (auto toolButton = child.try_as<Controls::InkToolbarToolButton>())
        {
            if (IsButtonChecked(toolButton))
            {
                // A programmatically-checked tool button becomes the active tool (glyph updated in OnActiveToolChanged).
                if (ActiveTool() != toolButton)
                {
                    ActiveTool(toolButton);
                }
            }
        }
    }

    // Flyout open/close bookkeeping

    void InkToolbar::ShowFlyout(OpenFlyout const& request, Xaml::FrameworkElement const& anchor)
    {
        auto flyout = request.m_flyout;
        if (flyout.IsOpen() || std::any_of(m_openFlyouts.begin(), m_openFlyouts.end(),
            [&](auto const& info) { return info.m_flyout == flyout; })) return;

        auto& info = m_openFlyouts.emplace_back(request);
        try
        {
            info.m_closedRegistrationToken = flyout.Closed({ get_weak(), &InkToolbar::OnFlyoutClosed });
            info.m_openedRegistrationToken = flyout.Opened({ get_weak(), &InkToolbar::OnFlyoutOpened });
            flyout.ShowAt(anchor);
        }
        catch (...)
        {
            if (!flyout.IsOpen()) OnFlyoutClosed(flyout, nullptr);
            throw;
        }
        if (!flyout.IsOpen()) OnFlyoutClosed(flyout, nullptr);
    }

    void InkToolbar::OnFlyoutClosed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& args)
    {
        UNREFERENCED_PARAMETER(args);

        auto flyout = sender.try_as<Controls::Primitives::FlyoutBase>();
        if (!flyout)
        {
            return;
        }

        auto found = std::find_if(m_openFlyouts.cbegin(), m_openFlyouts.cend(),
            [&](OpenFlyout const& of) { return of.m_flyout && of.m_flyout == flyout; });
        if (found == m_openFlyouts.cend())
        {
            return;   // Unknown flyout.
        }

        auto closed = *found;
        m_openFlyouts.erase(found);
        flyout.Closed(closed.m_closedRegistrationToken);
        flyout.Opened(closed.m_openedRegistrationToken);

        if (closed.m_toolButton)
        {
            // UWP: refresh the tool button's checked state + extension glyph now that its L3 has closed.

            UpdateToolButtonVisuals(closed.m_toolButton, ActiveTool());
        }
        else if (closed.m_menuButton)
        {
            if (auto menuAsStencil = closed.m_menuButton.try_as<Controls::InkToolbarStencilButton>())
            {
                auto stencilImpl = winrt::get_self<InkToolbarStencilButton>(menuAsStencil);
                if (stencilImpl->IsAnyStencilSelected())
                {
                    bool shouldShowExtensionGlyph =
                        (stencilImpl->NumberOfStencils() > 1) &&
                        (IsButtonChecked(closed.m_menuButton) == InkToolbarMenuButtonCheckedState::Checked);
                    closed.m_menuButton.IsExtensionGlyphShown(shouldShowExtensionGlyph);
                }
                else
                {
                    closed.m_menuButton.IsExtensionGlyphShown(false);
                    SetButtonCheck(closed.m_menuButton, InkToolbarMenuButtonCheckedState::Unchecked);
                }
            }
        }

        auto button = closed.m_toolButton
            ? closed.m_toolButton.as<Xaml::UIElement>()
            : closed.m_menuButton.as<Xaml::UIElement>();
        // The dropdown may have lost its content while open (e.g. ConfigurationContent cleared); then the button
        // no longer has one and reads as a leaf node.
        const bool stillHasDropDown = closed.m_toolButton
            ? winrt::get_self<InkToolbarToolButton>(closed.m_toolButton)->HasL3()
            : winrt::get_self<InkToolbarMenuButton>(closed.m_menuButton)->HasL3();
        ink::NotifyExpansion(
            button, Automation::ExpandCollapseState::Expanded,
            stillHasDropDown ? Automation::ExpandCollapseState::Collapsed : Automation::ExpandCollapseState::LeafNode);
    }

    // When an L3 opens, move focus into the relevant control (pen color / eraser / stencil selection).
    void InkToolbar::OnFlyoutOpened(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& args)
    {
        UNREFERENCED_PARAMETER(args);

        auto flyout = sender.try_as<Controls::Primitives::FlyoutBase>();
        if (!flyout)
        {
            return;
        }

        auto found = std::find_if(m_openFlyouts.cbegin(), m_openFlyouts.cend(),
            [&](OpenFlyout const& of) { return of.m_flyout && of.m_flyout == flyout; });
        if (found == m_openFlyouts.cend())
        {
            return;
        }

        // Focus may synchronously dismiss the flyout. Retain its parts instead of
        // keeping an iterator into m_openFlyouts across the focus callbacks.
        auto opened = *found;
        if (auto presenter = get_self<Primitives::implementation::FlyoutBase>(flyout)->presenter.get())
        {
            auto name = Automation::AutomationProperties::GetName(flyout);
            if (!name.empty()) Automation::AutomationProperties::SetName(presenter, name);
        }

        if (opened.m_penL3)
        {
            auto config = winrt::get_self<InkToolbarPenConfigurationControl>(opened.m_penL3);
            if (m_widthFocused) config->SetFocusToWidthSlider(Xaml::FocusState::Programmatic);
            else config->SetFocusToSelectedColor(Xaml::FocusState::Programmatic);
        }
        else if (opened.m_toolButton)
        {
            if (auto eraserButton = opened.m_toolButton.try_as<Controls::InkToolbarEraserButton>())
            {
                winrt::get_self<InkToolbarEraserButton>(eraserButton)->SetFocusToSelectedEraser(Xaml::FocusState::Programmatic);
            }
        }

        if (!flyout.IsOpen()) return;
        auto button = opened.m_toolButton
            ? opened.m_toolButton.as<Xaml::UIElement>()
            : opened.m_menuButton.as<Xaml::UIElement>();
        ink::NotifyExpansion(
            button, Automation::ExpandCollapseState::Collapsed, Automation::ExpandCollapseState::Expanded);
    }

    // ---- Visual / flyout helpers ---------------------------------------------------------------

    void InkToolbar::HideAllFlyouts()
    {
        // FlyoutBase::Hide() raises Closed, and OnFlyoutClosed() erases entries from m_openFlyouts.
        // Snapshot the flyout references first so hiding does not invalidate the iterator. (This helper has
        // no UWP counterpart; it is added for the lift's synchronous Closed/erase behavior.)
        std::vector<Controls::Primitives::FlyoutBase> flyoutsToHide;
        flyoutsToHide.reserve(m_openFlyouts.size());
        for (auto const& openFlyout : m_openFlyouts)
        {
            if (openFlyout.m_flyout)
            {
                flyoutsToHide.push_back(openFlyout.m_flyout);
            }
        }
        for (auto const& flyout : flyoutsToHide)
        {
            flyout.Hide();
        }
    }

    // Reflect a tool button's active/checked state and extension glyph. (Faithful port of the UWP
    // UpdateToolButtonVisuals: checked iff it is the active tool and enabled; the extension glyph is shown
    // only when the checked button has an attached flyout with additional options.)
    void InkToolbar::UpdateToolButtonVisuals(Controls::InkToolbarToolButton const& button, Controls::InkToolbarToolButton const& activeTool)
    {
        if (!button)
        {
            return;
        }

        bool isActive = (button == activeTool);

        // UWP gates the checked state on IsEnabled: a disabled tool button is never shown checked.
        bool isEnabled = button.IsEnabled();
        SetButtonCheck(button, isEnabled ? isActive : false);

        // Tie the extension (chevron) glyph to whether the checked button has a dropdown with additional
        // options (InkToolbarToolButton::HasL3).
        bool hasMore = IsButtonChecked(button) && winrt::get_self<InkToolbarToolButton>(button)->HasL3();
        button.IsExtensionGlyphShown(hasMore);
    }

    void InkToolbar::UpdateToolButtonVisuals()
    {
        auto activeTool = ActiveTool();
        if (m_buttonManager)
        {
            m_buttonManager->ForEachToolButton([&](Controls::InkToolbarToolButton const& b) { UpdateToolButtonVisuals(b, activeTool); });
        }
    }

    // Per-property handlers

    void InkToolbar::OnActiveToolChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        // The active tool can change many ways (e.g. access key); make sure open flyouts close on change.
        HideAllFlyouts();

        auto oldTool = args.OldValue().try_as<Controls::InkToolbarToolButton>();
        auto newTool = args.NewValue().try_as<Controls::InkToolbarToolButton>();

        if (newTool == oldTool)
        {
            return;
        }

        // Only a real switch counts; the initial auto-population assignment has no old tool.
        if (oldTool && newTool)
        {
            // Telemetry-only work on a live control path, so it must not disturb the tool change.
            try
            {
                InkTelemetry::RecordToolSwitch(m_telemetryState, static_cast<uint32_t>(newTool.ToolKind()));
            }
            catch (...)
            {
            }
        }

        if (oldTool)
        {
            UpdateToolButtonVisuals(oldTool, newTool);

            // The tool name carries its selected state, so refresh it for the tool that just lost selection.
            if (auto oldPeer = Automation::Peers::FrameworkElementAutomationPeer::FromElement(oldTool))
            {
                oldPeer.RaisePropertyChangedEvent(
                    Automation::AutomationElementIdentifiers::NameProperty(), winrt::box_value(L""), winrt::box_value(oldPeer.GetName()));
            }
        }

        Controls::InkToolbarPenButton penButton{ nullptr };
        if (newTool)
        {
            UpdateToolButtonVisuals(newTool, newTool);
            penButton = newTool.try_as<Controls::InkToolbarPenButton>();

            // Announce the new tool to Narrator; without an ElementSelected event, picking a tool is silent.
            if (Automation::Peers::AutomationPeer::ListenerExists(Automation::Peers::AutomationEvents::SelectionItemPatternOnElementSelected))
            {
                auto peer = Automation::Peers::FrameworkElementAutomationPeer::FromElement(newTool);
                if (!peer)
                {
                    peer = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(newTool);
                }
                if (peer)
                {
                    peer.RaiseAutomationEvent(Automation::Peers::AutomationEvents::SelectionItemPatternOnElementSelected);

                    // "selected" is folded into the name, so re-raise Name; without this Narrator only reads
                    // the selected state the first time and stays silent on later tool changes.
                    peer.RaisePropertyChangedEvent(
                        Automation::AutomationElementIdentifiers::NameProperty(), winrt::box_value(L""), winrt::box_value(peer.GetName()));
                }
            }
        }

        if (penButton)
        {
            // The new tool is a pen: push its drawing attributes to the canvas.
            UpdateInkDrawingAttributes(newTool);
        }
        else
        {
            // Not a pen: still need to change modes on the canvas (eraser / custom tool).
            ApplyToolStateToInkCanvas();
        }

        // Remember the most-recent non-eraser tool (restored after "Clear all").
        if (newTool && !newTool.try_as<Controls::InkToolbarEraserButton>())
        {
            m_mostRecentNonEraserTool = winrt::make_weak(newTool);
        }

        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::InkToolbar, Object>>(
            L"Microsoft.UI.Xaml.Controls.InkToolbar.ActiveToolChanged", self().as<Controls::InkToolbar>(), nullptr);
    }

    void InkToolbar::OnInkDrawingAttributesChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(args);
        ApplyToolStateToInkCanvas();
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::InkToolbar, Object>>(
            L"Microsoft.UI.Xaml.Controls.InkToolbar.InkDrawingAttributesChanged", self().as<Controls::InkToolbar>(), nullptr);
    }

    // ---- InkPresenter integration (faithful port; lift routes canvas config through the InkCanvas's
    //      marshaling InkPresenter proxy, whose OS presenter lives on the ink thread) ---------------

    muxc::InkPresenter InkToolbar::GetInkPresenter()
    {
        // TargetInkPresenter wins over TargetInkCanvas (see OnTargetInkCanvasChanged).
        if (auto targetInkPresenter = TargetInkPresenter())
        {
            return targetInkPresenter;
        }
        if (auto canvas = TargetInkCanvas())
        {
            return canvas.InkPresenter();
        }
        return nullptr;
    }

    muxc::InkPresenter InkToolbar::GetInkPresenter(Controls::InkToolbar const& inkToolbar)
    {
        return winrt::get_self<InkToolbar>(inkToolbar)->GetInkPresenter();
    }

    // Current InkPresenter.HighContrastAdjustment as an int (0 UseSystemColorsWhenNecessary, 1 UseSystemColors,
    // 2 UseOriginalColors), read from the resolved presenter.
    int32_t InkToolbar::GetHighContrastAdjustmentValue()
    {
        if (auto presenter = GetInkPresenter())
        {
            return static_cast<int32_t>(presenter.HighContrastAdjustment());
        }
        return 0; // UseSystemColorsWhenNecessary
    }

    // Build the drawing attributes for the active pen tool and push them onto the container's
    // InkDrawingAttributes DP (which then flows to the canvas via OnInkDrawingAttributesChanged).
    void InkToolbar::UpdateInkDrawingAttributes(Controls::InkToolbarToolButton const& toolButton)
    {
        auto penButton = toolButton.try_as<Controls::InkToolbarPenButton>();
        if (!penButton)
        {
            return;
        }

        auto attrs = winrt::get_self<InkToolbarPenButton>(penButton)->CreateInkDrawingAttributes();
        update(InkDrawingAttributesDescriptor, Source::Local, attrs);
    }

    void InkToolbar::ApplyToolStateToInkCanvas()
    {
        auto activeTool = ActiveTool();
        if (!activeTool)
        {
            return;
        }

        // Resolved presenter, so the TargetInkPresenter path is driven too, not just TargetInkCanvas.
        // Driving it through the proxy keeps the presenter's UI-thread cache (Mode, default drawing
        // attributes) in sync while it internally marshals each call to the ink thread.
        auto proxy = GetInkPresenter();
        if (!proxy)
        {
            return;
        }

        auto toolKind = activeTool.ToolKind();
        auto penButton = activeTool.try_as<Controls::InkToolbarPenButton>();

        switch (toolKind)
        {
        case Controls::InkToolbarTool::BallpointPen:
        case Controls::InkToolbarTool::Pencil:
        case Controls::InkToolbarTool::Highlighter:
        case Controls::InkToolbarTool::CustomPen:
            proxy.InputProcessingConfiguration().Mode(InkDrawingAttributes()
                ? Controls::InkInputProcessingMode::Inking : Controls::InkInputProcessingMode::None);
            break;
        case Controls::InkToolbarTool::Eraser:
            proxy.InputProcessingConfiguration().Mode(Controls::InkInputProcessingMode::Erasing);
            break;
        default:
            // For all other categories, shut off inking so the previous tool doesn't keep drawing.
            proxy.InputProcessingConfiguration().Mode(Controls::InkInputProcessingMode::None);
            break;
        }

        // For pens and the eraser, push the current default drawing attributes.
        if (penButton || toolKind == Controls::InkToolbarTool::Eraser)
        {
            if (auto attrs = InkDrawingAttributes())
            {
                proxy.UpdateDefaultDrawingAttributes(attrs);
            }
        }

        UpdateButtonDirection();
    }

    // ---- Flyout placement + orientation (faithful ports of UWP @1170-1290) ----------------------

    void InkToolbar::OnButtonFlyoutPlacementChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        auto oldPlacement = winrt::unbox_value_or<Controls::InkToolbarButtonFlyoutPlacement>(args.OldValue(), Controls::InkToolbarButtonFlyoutPlacement::Auto);
        auto newPlacement = winrt::unbox_value_or<Controls::InkToolbarButtonFlyoutPlacement>(args.NewValue(), Controls::InkToolbarButtonFlyoutPlacement::Auto);
        if (oldPlacement != newPlacement)
        {
            UpdateButtonDirection();
        }
    }

    void InkToolbar::UpdateButtonDirection()
    {
        if (!m_buttonManager)
        {
            return;
        }

        auto direction = ButtonFlyoutPlacement();
        m_buttonManager->ForEachToolButton([&](Controls::InkToolbarToolButton const& b) { winrt::get_self<InkToolbarToolButton>(b)->SetButtonDirection(direction); });
        m_buttonManager->ForEachToggleButton([&](Controls::InkToolbarToggleButton const& b) { winrt::get_self<InkToolbarToggleButton>(b)->SetButtonDirection(direction); });
        m_buttonManager->ForEachMenuButton([&](Controls::InkToolbarMenuButton const& b) { winrt::get_self<InkToolbarMenuButton>(b)->SetButtonDirection(direction); });
    }

    void InkToolbar::OnOrientationChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        auto oldOrientation = winrt::unbox_value_or<Controls::Orientation>(args.OldValue(), Controls::Orientation::Horizontal);
        auto newOrientation = winrt::unbox_value_or<Controls::Orientation>(args.NewValue(), Controls::Orientation::Horizontal);
        if (oldOrientation != newOrientation)
        {
            UpdateInkToolbarOrientation(newOrientation);
        }
    }

    void InkToolbar::UpdateInkToolbarOrientation(Controls::Orientation orientation)
    {
        if (auto panel = GetTemplateChild(L"Panel").try_as<Controls::StackPanel>())
        {
            panel.Orientation(orientation);
        }
        // else: template not applied yet.
    }

    // ---- Children observation (faithful port of UWP @325 / @2114) -------------------------------

    void InkToolbar::OnChildrenChanged(winrt::Windows::Foundation::Collections::IObservableVector<Xaml::DependencyObject> const& sender, winrt::Windows::Foundation::Collections::IVectorChangedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);

        auto children = Children();
        uint32_t index = args.Index();

        switch (args.CollectionChange())
        {
        case winrt::Windows::Foundation::Collections::CollectionChange::ItemInserted:
        {
            auto newChild = children.GetAt(index).try_as<Xaml::UIElement>();
            if (index > m_childrenMirror.size()) { throw winrt::hresult_out_of_bounds(); }
            m_childrenMirror.insert(m_childrenMirror.begin() + index, TrackChild(newChild));
            if (newChild) { OnChildAdded(newChild); }
            break;
        }
        case winrt::Windows::Foundation::Collections::CollectionChange::ItemRemoved:
        {
            if (index >= m_childrenMirror.size()) { throw winrt::hresult_out_of_bounds(); }
            auto oldChild = m_childrenMirror[index]->get();
            m_childrenMirror.erase(m_childrenMirror.begin() + index);
            if (oldChild) { OnChildRemoved(oldChild); }
            break;
        }
        case winrt::Windows::Foundation::Collections::CollectionChange::ItemChanged:
        {
            auto newChild = children.GetAt(index).try_as<Xaml::UIElement>();
            if (index >= m_childrenMirror.size()) { throw winrt::hresult_out_of_bounds(); }
            auto oldChild = m_childrenMirror[index]->get();
            m_childrenMirror[index] = TrackChild(newChild);
            if (oldChild) { OnChildRemoved(oldChild); }
            if (newChild) { OnChildAdded(newChild); }
            break;
        }
        case winrt::Windows::Foundation::Collections::CollectionChange::Reset:
        {
            auto previous = std::exchange(m_childrenMirror, {});
            for (auto const& ref : previous)
                if (auto item = ref->get()) OnChildRemoved(item);
            for (auto const& value : children)
            {
                auto child = value.try_as<Xaml::UIElement>();
                m_childrenMirror.push_back(TrackChild(child));
                if (child) OnChildAdded(child);
            }
            break;
        }
        }
    }

    void InkToolbar::OnChildAdded(Xaml::UIElement const& child)
    {
        if (!m_buttonManager->AddButton(child))
        {
            return;   // Duplicate or illegal content; ignore.
        }

        ConfigureAddedChild(child);
        m_childrenDirty = true;
        InvalidateMeasure();
    }

    void InkToolbar::ConfigureAddedChild(Xaml::UIElement const& child)
    {
        // Tool buttons + menu buttons get a back-pointer to this toolbar.
        if (auto toolButton = child.try_as<Controls::InkToolbarToolButton>())
        {
            winrt::get_self<InkToolbarToolButton>(toolButton)->SetParentInkToolbar(this->self().as<Controls::InkToolbar>());
        }

        // Pen buttons: observe SelectedBrush / SelectedStrokeWidth so we can refire drawing-attribute changes.
        if (auto penButton = child.try_as<Controls::InkToolbarPenButton>())
        {
            auto penButtonDO = penButton.as<Xaml::DependencyObject>();
            PenCallbacks subscription{ winrt::make_weak(penButton) };
            subscription.brush = penButtonDO.RegisterPropertyChangedCallback(
                Controls::InkToolbarPenButton::SelectedBrushProperty(),
                { get_weak(), &InkToolbar::OnAnySelectedPenPropertyChanged });
            subscription.width = penButtonDO.RegisterPropertyChangedCallback(
                Controls::InkToolbarPenButton::SelectedStrokeWidthProperty(),
                { get_weak(), &InkToolbar::OnAnySelectedPenPropertyChanged });
            if (penButton.try_as<Controls::InkToolbarCustomPenButton>())
                subscription.custom = penButtonDO.RegisterPropertyChangedCallback(
                    Controls::InkToolbarCustomPenButton::CustomPenProperty(),
                    { get_weak(), &InkToolbar::OnAnySelectedPenPropertyChanged });
            m_penCallbacks.push_back(subscription);
        }

        if (auto menuButton = child.try_as<Controls::InkToolbarMenuButton>())
        {
            winrt::get_self<InkToolbarMenuButton>(menuButton)->SetParentInkToolbar(this->self().as<Controls::InkToolbar>());
        }
    }

    void InkToolbar::OnChildRemoved(Xaml::UIElement const& child)
    {
        ConfigureRemovedChild(child);
        m_childrenDirty = true;
        InvalidateMeasure();
    }

    void InkToolbar::ConfigureRemovedChild(Xaml::UIElement const& child)
    {
        if (auto button = child.try_as<Controls::InkToolbarToolButton>())
        {
            winrt::get_self<InkToolbarToolButton>(button)->SetParentInkToolbar(nullptr);
            std::erase_if(m_penCallbacks, [&](PenCallbacks const& registered)
            {
                auto pen = registered.button.get();
                if (!pen) return true;
                if (pen != child) return false;
                pen.UnregisterPropertyChangedCallback(Controls::InkToolbarPenButton::SelectedBrushProperty(), registered.brush);
                pen.UnregisterPropertyChangedCallback(Controls::InkToolbarPenButton::SelectedStrokeWidthProperty(), registered.width);
                if (registered.custom)
                    pen.UnregisterPropertyChangedCallback(Controls::InkToolbarCustomPenButton::CustomPenProperty(), registered.custom);
                return true;
            });
            if (button == ActiveTool()) ActiveTool(nullptr);
        }
        if (auto menu = child.try_as<Controls::InkToolbarMenuButton>())
            winrt::get_self<InkToolbarMenuButton>(menu)->SetParentInkToolbar(nullptr);
        m_buttonManager->RemoveButton(child);
    }

    // When the active pen's brush/width changes, rebuild + push its drawing attributes.
    void InkToolbar::OnAnySelectedPenPropertyChanged(Xaml::DependencyObject const& obj, Xaml::DependencyProperty const& dp)
    {
        UNREFERENCED_PARAMETER(dp);
        if (auto toolButton = obj.try_as<Controls::InkToolbarToolButton>())
        {
            if (ActiveTool() == toolButton)
            {
                UpdateInkDrawingAttributes(toolButton);
            }
        }
    }

    // ---- Population (faithful port of UWP MeasureOverrideImpl @1859) -----------------------------

    winrt::Windows::Foundation::Collections::IVector<Xaml::UIElement> InkToolbar::FindTemplatePanelChildren()
    {
        if (auto panel = GetTemplateChild(L"Panel").try_as<Controls::Panel>())
        {
            return panel.Children();
        }
        return nullptr;
    }

    winrt::Windows::Foundation::Size InkToolbar::MeasureOverride(winrt::Windows::Foundation::Size const& availableSize)
    {
        UpdateInkToolbarOrientation(Orientation());

        if (m_childrenDirty)
        {
            // Auto-population is performed at most once.
            if (!m_autoPopulated)
            {
                PerformAutoPopulation();
                m_autoPopulated = true;
            }

            // Order the buttons and replace the template panel's children with the ordered set.
            if (auto targetChildren = FindTemplatePanelChildren())
            {
                targetChildren.Clear();
                for (auto const& item : OrderChildren())
                {
                    targetChildren.Append(item);
                }

            }

            // Select the first pen button if nothing is active yet.
            if (!ActiveTool())
            {
                if (auto firstButton = m_buttonManager->GetFirstPenButton())
                {
                    ActiveTool(firstButton.as<Controls::InkToolbarToolButton>());
                }
            }

            UpdateToolButtonVisuals();
            m_childrenDirty = false;

            ReportUsageTelemetry();
        }

        return FrameworkElement::MeasureOverride(availableSize);
    }

    Automation::Peers::AutomationPeer InkToolbar::OnCreateAutomationPeer()
    {
        return Automation::Peers::InkToolbarAutomationPeer(self().as<Controls::InkToolbar>());
    }

    // Reported once per toolbar, after auto-population has settled on an active tool.
    void InkToolbar::ReportUsageTelemetry() noexcept
    {
        // Reading the dependency properties below can throw, and this is noexcept; telemetry must never
        // be the reason the toolbar stops working.
        try
        {
            auto const activeTool = ActiveTool();
            auto const toolKind = activeTool
                ? static_cast<uint32_t>(activeTool.ToolKind())
                : static_cast<uint32_t>(Controls::InkToolbarTool::CustomTool) + 1;   // sentinel: no active tool

            InkTelemetry::ReportToolbarUsage(
                m_telemetryState,
                static_cast<uint32_t>(InitialControls()),
                static_cast<uint32_t>(Orientation()),
                toolKind,
                TargetInkCanvas() != nullptr,
                TargetInkPresenter() != nullptr);
        }
        catch (...)
        {
        }
    }

    // Ruler / stencil checked handlers

    void InkToolbar::OnIsRulerButtonCheckedChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        bool oldValue = winrt::unbox_value_or<bool>(args.OldValue(), false);
        bool newValue = winrt::unbox_value_or<bool>(args.NewValue(), false);
        if (newValue == oldValue)
        {
            return;
        }

        auto button = m_buttonManager->GetRulerButton();
        if (!button) return;
        SetButtonCheck(button.as<Controls::InkToolbarToggleButton>(), newValue);
        SetStencilVisibility(newValue, Controls::InkToolbarStencilKind::Ruler);
    }

    void InkToolbar::OnIsStencilButtonCheckedChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        bool oldValue = winrt::unbox_value_or<bool>(args.OldValue(), false);
        bool newValue = winrt::unbox_value_or<bool>(args.NewValue(), false);
        if (newValue == oldValue)
        {
            return;
        }

        auto stencilButton = m_buttonManager->GetStencilButton();
        if (!stencilButton)
        {
            return;
        }

        if (newValue)
        {
            ShowLastSelectedStencil(stencilButton);
        }
        else
        {
            HideAllStencils(stencilButton);
        }

        // Keep the button's IsChecked consistent with the new value.
        SetButtonCheck(stencilButton.as<muxcp::ToggleButton>(), newValue);

        // Raise IsStencilButtonCheckedChanged with the current stencil kind.
        auto eventArgs = winrt::make<InkToolbarIsStencilButtonCheckedChangedEventArgs>(
            stencilButton, stencilButton.SelectedStencil());
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::InkToolbar, Controls::InkToolbarIsStencilButtonCheckedChangedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.InkToolbar.IsStencilButtonCheckedChanged", self().as<Controls::InkToolbar>(), eventArgs);
    }

    // ---- Stencils (faithful orchestration; lift adaptation: stencils are created through the target
    //      InkPresenter proxy, since the OS InkPresenterInternal::GetStencils used by UWP is not available
    //      in the lift) ---------------------------------------------------------------------------------

    void InkToolbar::SetStencilVisibility(bool isVisible, Controls::InkToolbarStencilKind kind)
    {
        auto stencilButton = m_buttonManager->GetStencilButton();
        if (!stencilButton)
        {
            if (kind == Controls::InkToolbarStencilKind::Ruler && m_buttonManager->GetRulerButton())
            {
                if (auto presenter = GetInkPresenter())
                {
                    get_self<implementation::InkPresenter>(presenter)->SetRulerEnabled(isVisible);
                    m_rulerVisible = isVisible;
                }
            }
            return;
        }

        // The OS presenter lives on the ink thread, so stencil creation and visibility are
        // driven through the InkPresenter proxy, which marshals them there. Honor the
        // TargetInkPresenter-over-TargetInkCanvas precedence (see OnTargetInkCanvasChanged).
        Controls::InkPresenter proxy{ nullptr };
        if (auto target = TargetInkPresenter())
        {
            proxy = target.try_as<muxc::InkPresenter>();
        }
        else if (auto targetInkCanvas = TargetInkCanvas())
        {
            proxy = targetInkCanvas.InkPresenter();
        }
        if (!proxy)
        {

            // returns null when neither target is set and SetStencilVisibility guards with if (inkPresenter).
            return;
        }
        auto proxyImpl = winrt::get_self<implementation::InkPresenter>(proxy);
        auto stencilImpl = winrt::get_self<InkToolbarStencilButton>(stencilButton);

        // UWP parity: expose the shown stencil through InkToolbarStencilButton.Ruler / Protractor so apps can
        // position it (Transform) and hit-test against it. The OS stencils are agile.
        // Show it and record the state first, and set the app-visible property last: setting it can run app code
        // (a property-changed callback) that changes the target. Recording first means the target-change cleanup
        // sees this stencil and hides it on this canvas; and the property is only set if the target is still this one.
        auto isStillTarget = [this, &proxy]()
        {
            muxc::InkPresenter current{ nullptr };
            if (auto target = TargetInkPresenter()) { current = target.try_as<muxc::InkPresenter>(); }
            else if (auto canvas = TargetInkCanvas()) { current = canvas.InkPresenter(); }
            return current == proxy;
        };
        switch (kind)
        {
        case Controls::InkToolbarStencilKind::Ruler:
        {
            auto ruler = isVisible ? proxyImpl->EnsureRuler() : nullptr;
            proxyImpl->SetRulerEnabled(isVisible);
            m_rulerVisible = isVisible;
            if (ruler && isStillTarget())
            {
                stencilImpl->update(InkToolbarStencilButton::RulerDescriptor, Source::Local, ruler);
            }
            break;
        }
        case Controls::InkToolbarStencilKind::Protractor:
        {
            auto protractor = isVisible ? proxyImpl->EnsureProtractor() : nullptr;
            proxyImpl->SetProtractorEnabled(isVisible);
            m_protractorVisible = isVisible;
            if (protractor && isStillTarget())
            {
                stencilImpl->update(InkToolbarStencilButton::ProtractorDescriptor, Source::Local, protractor);
            }
            break;
        }
        default:
            break;
        }
    }

    void InkToolbar::ShowSingleStencil(Controls::InkToolbarStencilButton const& stencilButton, Controls::InkToolbarStencilKind kind)
    {
        if (!stencilButton)
        {
            return;
        }

        auto stencilImpl = winrt::get_self<InkToolbarStencilButton>(stencilButton);
        stencilImpl->SetAllStencilItemsCheck(false);

        switch (kind)
        {
        case Controls::InkToolbarStencilKind::Ruler:
            SetStencilVisibility(false, Controls::InkToolbarStencilKind::Protractor);
            SetStencilVisibility(true, Controls::InkToolbarStencilKind::Ruler);
            break;
        case Controls::InkToolbarStencilKind::Protractor:
            SetStencilVisibility(false, Controls::InkToolbarStencilKind::Ruler);
            SetStencilVisibility(true, Controls::InkToolbarStencilKind::Protractor);
            break;
        default:
            throw winrt::hresult_invalid_argument(L"Unexpected stencil kind");
        }

        stencilImpl->SetL3StencilItemCheck(kind, true);
        stencilButton.SelectedStencil(kind);
    }

    void InkToolbar::HideAllStencils(Controls::InkToolbarStencilButton const& stencilButton)
    {
        if (!stencilButton)
        {
            return;
        }

        winrt::get_self<InkToolbarStencilButton>(stencilButton)->SetAllStencilItemsCheck(false);
        SetStencilVisibility(false, Controls::InkToolbarStencilKind::Protractor);
        SetStencilVisibility(false, Controls::InkToolbarStencilKind::Ruler);
    }

    void InkToolbar::ShowLastSelectedStencil(Controls::InkToolbarStencilButton const& stencilButton)
    {
        if (!stencilButton)
        {
            return;
        }
        ShowSingleStencil(stencilButton, stencilButton.SelectedStencil());
    }

    // Which stencil (if any) is currently visible on the presenter. Lift adaptation: read the tracked state set by
    // SetStencilVisibility (UWP walked InkPresenterInternal::GetStencils, which is internal-only).
    bool InkToolbar::IsAnyStencilVisible(winrt::Windows::UI::Input::Inking::InkPresenter const& inkPresenter, Controls::InkToolbarStencilKind& kind)
    {
        UNREFERENCED_PARAMETER(inkPresenter);

        auto stencilButton = m_buttonManager->GetStencilButton();
        if (!stencilButton)
        {
            return false;
        }

        if (m_rulerVisible)
        {
            kind = Controls::InkToolbarStencilKind::Ruler;
            return true;
        }
        if (m_protractorVisible)
        {
            kind = Controls::InkToolbarStencilKind::Protractor;
            return true;
        }
        return false;
    }

    // ---- Ruler / stencil button state (lift-adapted: driven via the tracked stencil state) ----

    void InkToolbar::UpdateRulerButtonState()
    {
        auto rulerButton = m_buttonManager->GetToggleButton(Controls::InkToolbarToggle::Ruler);
        if (!rulerButton)
        {
            return;
        }

        bool isRulerVisible = IsButtonChecked(rulerButton);
        if (isRulerVisible)
        {
            SetStencilVisibility(true, Controls::InkToolbarStencilKind::Ruler);
        }

        SetButtonCheck(rulerButton, isRulerVisible);
        IsRulerButtonChecked(isRulerVisible);
    }

    void InkToolbar::UpdateStencilButtonState()
    {
        auto stencilButton = m_buttonManager->GetStencilButton();
        if (!stencilButton)
        {
            return;
        }

        Controls::InkToolbarStencilKind kind{ Controls::InkToolbarStencilKind::Ruler };
        bool isStencilVisible = IsAnyStencilVisible(nullptr, kind);

        if (isStencilVisible)
        {
            stencilButton.SelectedStencil(kind);
            SetButtonCheck(stencilButton.as<muxcp::ToggleButton>(), true);
            IsStencilButtonChecked(true);
        }
        else
        {
            SetButtonCheck(stencilButton.as<muxcp::ToggleButton>(), false);
            IsStencilButtonChecked(false);
            stencilButton.IsExtensionGlyphShown(false);
        }
    }

    // Target InkCanvas / InkPresenter

    void InkToolbar::OnTargetInkCanvasChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        // If TargetInkPresenter is explicitly set, it wins over the canvas (per API review); do nothing.
        if (TargetInkPresenter())
        {
            return;
        }

        auto getPresenter = [](winrt::Windows::Foundation::IInspectable const& val) -> muxc::InkPresenter
        {
            if (auto canvas = val.try_as<Controls::InkCanvas>())
            {
                return canvas.InkPresenter();
            }
            return nullptr;
        };

        OnTargetInkPresenterChanged(getPresenter(args.OldValue()), getPresenter(args.NewValue()));
    }

    void InkToolbar::OnTargetInkPresenterChanged(Xaml::DependencyPropertyChangedEventArgs const& args)
    {
        auto resolve = [this](winrt::Windows::Foundation::IInspectable const& val) -> muxc::InkPresenter
        {
            if (auto presenter = val.try_as<muxc::InkPresenter>())
            {
                return presenter;
            }
            // Cleared: fall back to the target InkCanvas's presenter, if any (both can be set; presenter wins).
            if (auto canvas = TargetInkCanvas())
            {
                return canvas.InkPresenter();
            }
            return nullptr;
        };

        OnTargetInkPresenterChanged(resolve(args.OldValue()), resolve(args.NewValue()));
    }

    void InkToolbar::OnTargetInkPresenterChanged(
        muxc::InkPresenter const& oldInkPresenter,
        muxc::InkPresenter const& newInkPresenter)
    {
        if (oldInkPresenter == newInkPresenter) return;

        // Stencils belong to a specific OS presenter. Both TargetInkCanvas and
        // TargetInkPresenter can change the effective presenter.
        if (oldInkPresenter && (m_rulerVisible || m_protractorVisible))
        {
            auto previous = get_self<implementation::InkPresenter>(oldInkPresenter);
            if (m_rulerVisible) previous->SetRulerEnabled(false);
            if (m_protractorVisible) previous->SetProtractorEnabled(false);
        }
        m_rulerVisible = m_protractorVisible = false;
        if (auto stencil = m_buttonManager->GetStencilButton())
        {
            auto impl = get_self<InkToolbarStencilButton>(stencil);
            impl->update(InkToolbarStencilButton::RulerDescriptor, Source::Local, Object{ nullptr });
            if (GetInkPresenter() != newInkPresenter) return;
            impl->update(InkToolbarStencilButton::ProtractorDescriptor, Source::Local, Object{ nullptr });
            if (GetInkPresenter() != newInkPresenter) return;
        }

        UpdateRulerButtonState();
        UpdateStencilButtonState();
        ApplyToolStateToInkCanvas();
    }

    // Eraser L3 item click

    void InkToolbar::OnEraserL3ItemsClicked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(args);

        auto eraserButton = m_buttonManager->GetEraserButton();
        if (!eraserButton)
        {
            return;
        }

        auto name = sender.as<Xaml::FrameworkElement>().Name();
        auto eraserImpl = winrt::get_self<InkToolbarEraserButton>(eraserButton);
        bool isClearAll = false;

        if (name == L"StrokeEraser")
        {
            eraserImpl->SelectedEraser(InkToolbarEraserButton::EraserKind::Stroke);
        }
        else if (name == L"SmallEraser")
        {
            eraserImpl->SelectedEraser(InkToolbarEraserButton::EraserKind::PrecisionSmall);
        }
        else if (name == L"LargeEraser")
        {
            eraserImpl->SelectedEraser(InkToolbarEraserButton::EraserKind::PrecisionLarge);
        }
        else if (name == L"ClearAll")
        {
            isClearAll = true;
            // Restore the previous tool before notifying the app.
            SelectMostRecentNonEraserTool();
        }

        CloseL3(eraserButton.as<Controls::InkToolbarToolButton>());

        // Fire EraseAllClicked before clearing so undo can capture the strokes.
        if (isClearAll)
        {
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::InkToolbar, Object>>(
                L"Microsoft.UI.Xaml.Controls.InkToolbar.EraseAllClicked", self().as<Controls::InkToolbar>(), nullptr);

            if (!IsCustomDry())
            {
                ClearAllStrokes();
            }
        }
    }

    // ---- Misc helpers ---------------------------------------------------------------------------

    bool InkToolbar::IsCustomDry()
    {
        auto presenter = GetInkPresenter();
        return presenter && winrt::get_self<implementation::InkPresenter>(presenter)->IsCustomDrying();
    }

    void InkToolbar::ClearAllStrokes()
    {
        if (auto presenter = GetInkPresenter())
        {
            if (auto container = presenter.StrokeContainer())
            {
                container.Clear();
            }
        }
    }

    void InkToolbar::SelectMostRecentNonEraserTool()
    {
        if (auto tool = m_mostRecentNonEraserTool.get())
        {
            ActiveTool(tool);
        }
        else if (auto firstPen = m_buttonManager->GetFirstPenButton())
        {
            ActiveTool(firstPen.as<Controls::InkToolbarToolButton>());
        }
    }

    // Stencil L3 item click

    void InkToolbar::OnStencilL3ItemsClicked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(args);

        auto stencilButton = m_buttonManager->GetStencilButton();
        if (!stencilButton)
        {
            return;
        }

        auto flyoutItem = sender.try_as<Controls::InkToolbarFlyoutItem>();
        auto senderElement = sender.try_as<Xaml::FrameworkElement>();
        if (!flyoutItem || !senderElement)
        {
            return;
        }

        auto name = senderElement.Name();
        bool isItemChecked = flyoutItem.IsChecked();
        auto stencilImpl = winrt::get_self<InkToolbarStencilButton>(stencilButton);

        if (name == L"StencilRuler")
        {
            if (isItemChecked)
            {
                // Hide the protractor and show the ruler.
                ShowSingleStencil(stencilButton, Controls::InkToolbarStencilKind::Ruler);
            }
            else
            {
                SetStencilVisibility(false, Controls::InkToolbarStencilKind::Ruler);
            }

            stencilImpl->UpdateIcon(Controls::InkToolbarStencilKind::Ruler);
        }
        else if (name == L"StencilProtractor")
        {
            if (isItemChecked)
            {
                // Hide the ruler and show the protractor.
                ShowSingleStencil(stencilButton, Controls::InkToolbarStencilKind::Protractor);
            }
            else
            {
                SetStencilVisibility(false, Controls::InkToolbarStencilKind::Protractor);
            }

            stencilImpl->UpdateIcon(Controls::InkToolbarStencilKind::Protractor);
        }

        // Dismiss L3.
        CloseL3(stencilButton.as<Controls::InkToolbarMenuButton>());
    }

    // ---- Keyboard navigation between toolbar buttons (faithful port of UWP @3661/3940) ----------

    void InkToolbar::OnUnhandledButtonKeyPress(Xaml::UIElement const& button, Xaml::Input::KeyRoutedEventArgs const& e)
    {
        // Must use the actual visual children (not InkButtonManager's array) so that order-button placement is honored.
        auto children = FindTemplatePanelChildren();
        if (!children)
        {
            return;
        }

        uint32_t childCount = children.Size();
        if (childCount <= 1)
        {
            // No children, or only one child. No impact of moving focus within toolbar.
            return;
        }

        auto key = e.Key();
        uint32_t currentChildIndex = 0;
        uint32_t nextChildIndex = 0;
        bool found = false;
        bool focusSet = false;

        if (key == winrt::Windows::System::VirtualKey::Left || key == winrt::Windows::System::VirtualKey::Up)
        {
            found = children.IndexOf(button, currentChildIndex);
            if (found)
            {
                nextChildIndex = currentChildIndex;

                // Find the first enabled and visible child in front of the current child.
                while (nextChildIndex > 0)
                {
                    --nextChildIndex;

                    if (children.GetAt(nextChildIndex).Visibility() == Xaml::Visibility::Collapsed)
                    {
                        continue;
                    }

                    if (SetFocusToChild(children, nextChildIndex))
                    {
                        focusSet = true;
                        break;
                    }
                }

                // Can't find any enabled child in front of the current child; try wrapping around.
                if (!focusSet)
                {
                    nextChildIndex = childCount - 1;

                    while (nextChildIndex > currentChildIndex)
                    {
                        if (children.GetAt(nextChildIndex).Visibility() == Xaml::Visibility::Collapsed)
                        {
                            --nextChildIndex;
                            continue;
                        }

                        if (SetFocusToChild(children, nextChildIndex))
                        {
                            break;
                        }

                        --nextChildIndex;
                    }
                }
            }

            e.Handled(true);
        }
        else if (key == winrt::Windows::System::VirtualKey::Right || key == winrt::Windows::System::VirtualKey::Down)
        {
            found = children.IndexOf(button, currentChildIndex);
            if (found)
            {
                nextChildIndex = currentChildIndex;

                // Find the first enabled child after the current child.
                while (nextChildIndex < (childCount - 1))
                {
                    ++nextChildIndex;

                    if (children.GetAt(nextChildIndex).Visibility() == Xaml::Visibility::Collapsed)
                    {
                        continue;
                    }

                    if (SetFocusToChild(children, nextChildIndex))
                    {
                        focusSet = true;
                        break;
                    }
                }

                // Can't find any enabled child after the current child; try wrapping around.
                if (!focusSet)
                {
                    nextChildIndex = 0;

                    while (nextChildIndex < currentChildIndex)
                    {
                        if (children.GetAt(nextChildIndex).Visibility() == Xaml::Visibility::Collapsed)
                        {
                            ++nextChildIndex;
                            continue;
                        }

                        if (SetFocusToChild(children, nextChildIndex))
                        {
                            break;
                        }

                        ++nextChildIndex;
                    }
                }
            }

            e.Handled(true);
        }
    }

    bool InkToolbar::SetFocusToChild(winrt::Windows::Foundation::Collections::IVector<Xaml::UIElement> const& children, uint32_t index)
    {
        auto childControl = children.GetAt(index).try_as<Controls::Control>();
        if (!childControl || !childControl.IsEnabled())
        {
            return false;
        }

        return childControl.Focus(Xaml::FocusState::Keyboard);
    }

    // ---- ChangeToTool (faithful port of UWP @5499; UWP called it from the Surface Dial handler, which is
    //      unavailable in the lift, so this is currently unreferenced but kept for contract completeness) ----

    void InkToolbar::ChangeToTool(double delta)
    {
        auto toolButton = ActiveTool();
        auto toolButtonAsUIElement = toolButton ? toolButton.try_as<Xaml::UIElement>() : nullptr;

        if (!toolButton || !m_buttonManager->IsOneOfOurs(toolButtonAsUIElement))
        {
            // The 'equal' in 'greater than or equal' is significant: a 0 delta selects the first button.
            toolButton = (delta >= 0)
                ? m_buttonManager->GetFirstToolButton()
                : m_buttonManager->GetLastToolButton();
        }

        ActiveTool(toolButton);
    }

    void InkToolbar::replaced(Property const& key, Object const& old, Object const& value)
    {
        Control::replaced(key, old, value);
        if (key.owner == L"Microsoft.UI.Xaml.Controls.InkToolbar")
            OnPropertyChanged(make<Xaml::implementation::DependencyPropertyChangedEventArgs>(
                ::mux::runtime::property(key), old, value));
    }

    InkToolbar::Visual InkToolbar::default_content()
    {
        Controls::StackPanel panel;
        panel.Name(L"Panel");
        panel.Orientation(Orientation());
        return panel;
    }

    void InkToolbar::OnApplyTemplate() { m_childrenDirty = true; }

    Controls::Orientation InkToolbar::DefaultOrientation() { return Controls::Orientation::Horizontal; }

    void InkToolbar::OnPenL3ColorPickerGotFocus() { m_widthFocused = false; }

    void InkToolbar::OnPenL3StrokeWidthGotFocus() { m_widthFocused = true; }

    InkToolbar::TrackedChild InkToolbar::TrackChild(Xaml::UIElement const& value)
    {
        auto ref = std::make_unique<::mux::runtime::tracker_ref<Xaml::UIElement>>(tracking);
        ref->set(value);
        return ref;
    }
}
