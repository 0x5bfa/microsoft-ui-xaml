// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkButtonManager.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarMenuButton/InkToolbarMenuButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkCanvas/InkTelemetry.mux.h"
#include "Controls.InkToolbar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbar : generated::InkToolbarT<InkToolbar>
    {
        InkToolbar();
        Visual default_content() override;
        void OnApplyTemplate() override { m_childrenDirty = true; }
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Horizontal; }
        ~InkToolbar();

        // IFrameworkElementOverrides / IUIElementOverrides
        // NOTE: like UWP, the container populates its buttons in MeasureOverride (runs even when Children
        // change after template apply), not OnApplyTemplate.
        winrt::Windows::Foundation::Size MeasureOverride(winrt::Windows::Foundation::Size const& availableSize) override;
        Automation::Peers::AutomationPeer OnCreateAutomationPeer() override;

        // DependencyObject property-changed hook (dispatches to the per-property handlers).
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args);

        // Projected query methods.
        Controls::InkToolbarToolButton GetToolButton(Controls::InkToolbarTool tool);
        Controls::InkToolbarToggleButton GetToggleButton(Controls::InkToolbarToggle tool);
        Controls::InkToolbarMenuButton GetMenuButton(Controls::InkToolbarMenuKind menu);

        // ---- Static button check helpers (used across the cluster) ----
        static void SetButtonCheck(Controls::InkToolbarToolButton const& button, bool check);
        static void SetButtonCheck(Controls::InkToolbarToggleButton const& button, bool check);
        static void SetButtonCheck(Controls::InkToolbarMenuButton const& button, InkToolbarMenuButtonCheckedState check);
        static void SetButtonCheck(Controls::Primitives::ToggleButton const& button, bool check);
        static bool IsButtonChecked(Controls::InkToolbarToolButton const& button);
        static bool IsButtonChecked(Controls::InkToolbarToggleButton const& button);
        static bool IsButtonChecked(Controls::Primitives::ToggleButton const& button);
        static InkToolbarMenuButtonCheckedState IsButtonChecked(Controls::InkToolbarMenuButton const& button);

        // ---- Stencil kind conversion ----
        static winrt::Windows::UI::Input::Inking::InkPresenterStencilKind InkToolbarStencilKindToInkPresenterStencilKind(Controls::InkToolbarStencilKind kind);
        static Controls::InkToolbarStencilKind InkPresenterStencilKindToInkToolbarStencilKind(winrt::Windows::UI::Input::Inking::InkPresenterStencilKind kind);

        // ---- Pen L3 (PenConfigurationControl) callbacks ----
        void OnPenL3ColorPickerGotFocus() { m_widthFocused = false; }
        void OnPenL3StrokeWidthGotFocus() { m_widthFocused = true; }
        void DismissL3(Controls::InkToolbarPenConfigurationControl const& penL3);

        // ---- Eraser / Stencil L3 item click callbacks ----
        void OnEraserL3ItemsClicked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnStencilL3ItemsClicked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);

        // ---- Button actions (called by InkButtonManager) ----
        void ExecuteToolAction(Controls::InkToolbarToolButton const& toolButton, bool isNormalActivation);
        void ExecuteToggleAction(Controls::InkToolbarToggleButton const& toggleButton);
        void ExecuteMenuAction(Controls::InkToolbarMenuButton const& menuButton, bool isNormalActivation);
        void OnUnhandledButtonKeyPress(Xaml::UIElement const& button, Xaml::Input::KeyRoutedEventArgs const& args);
        bool SetFocusToChild(winrt::Windows::Foundation::Collections::IVector<Xaml::UIElement> const& children, uint32_t index);
        void OnCheckStateChanged(Xaml::UIElement const& child, bool checked);
        void ChangeToTool(double delta);

        // ---- L3 open/close (for automation peers) ----
        bool IsL3Open(Controls::InkToolbarToolButton const& toolButton);
        void OpenL3(Controls::InkToolbarToolButton const& toolButton);
        void CloseL3(Controls::InkToolbarToolButton const& toolButton);
        bool IsL3Open(Controls::InkToolbarMenuButton const& menuButton);
        void OpenL3(Controls::InkToolbarMenuButton const& menuButton);
        void CloseL3(Controls::InkToolbarMenuButton const& menuButton);

        static Controls::InkPresenter GetInkPresenter(Controls::InkToolbar const& inkToolbar);

        // Current InkPresenter.HighContrastAdjustment as an int (0/1/2), or the default when there is no target.
        int32_t GetHighContrastAdjustmentValue();

    private:
        friend class InkButtonManager;
        using TrackedChild = std::unique_ptr<::mux::runtime::tracker_ref<Xaml::UIElement>>;
        TrackedChild TrackChild(Xaml::UIElement const& value)
        {
            auto ref = std::make_unique<::mux::runtime::tracker_ref<Xaml::UIElement>>(tracking);
            ref->set(value);
            return ref;
        }

        // Children observation.
        void OnChildrenChanged(winrt::Windows::Foundation::Collections::IObservableVector<Xaml::DependencyObject> const& sender, winrt::Windows::Foundation::Collections::IVectorChangedEventArgs const& args);
        void OnChildAdded(Xaml::UIElement const& child);
        void OnChildRemoved(Xaml::UIElement const& child);
        void ConfigureAddedChild(Xaml::UIElement const& child);
        void ConfigureRemovedChild(Xaml::UIElement const& child);
        void PerformAutoPopulation();
        std::vector<Xaml::UIElement> OrderChildren();
        winrt::Windows::Foundation::Collections::IVector<Xaml::UIElement> FindTemplatePanelChildren();

        void OnFlyoutClosed(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& args);
        void OnFlyoutOpened(winrt::Windows::Foundation::IInspectable const& sender, winrt::Windows::Foundation::IInspectable const& args);
        void OnAnySelectedPenPropertyChanged(Xaml::DependencyObject const& obj, Xaml::DependencyProperty const& dp);

        // Per-property changed handlers.
        void OnActiveToolChanged(Xaml::DependencyPropertyChangedEventArgs const& args);
        void OnInkDrawingAttributesChanged(Xaml::DependencyPropertyChangedEventArgs const& args);
        void OnIsRulerButtonCheckedChanged(Xaml::DependencyPropertyChangedEventArgs const& args);
        void OnIsStencilButtonCheckedChanged(Xaml::DependencyPropertyChangedEventArgs const& args);
        void OnTargetInkCanvasChanged(Xaml::DependencyPropertyChangedEventArgs const& args);
        void OnButtonFlyoutPlacementChanged(Xaml::DependencyPropertyChangedEventArgs const& args);
        void OnOrientationChanged(Xaml::DependencyPropertyChangedEventArgs const& args);
        void OnTargetInkPresenterChanged(Xaml::DependencyPropertyChangedEventArgs const& args);
        void OnTargetInkPresenterChanged(
            Controls::InkPresenter const& oldInkPresenter,
            Controls::InkPresenter const& newInkPresenter);

        void UpdateButtonDirection();
        void UpdateInkToolbarOrientation(Controls::Orientation orientation);

        // Visuals / flyout helpers.
        void HideAllFlyouts();
        void UpdateToolButtonVisuals();
        void UpdateToolButtonVisuals(Controls::InkToolbarToolButton const& button, Controls::InkToolbarToolButton const& activeTool);

        // Stencils.
        void SetStencilVisibility(bool isVisible, Controls::InkToolbarStencilKind kind);
        void UpdateRulerButtonState();
        void UpdateStencilButtonState();
        void ShowSingleStencil(Controls::InkToolbarStencilButton const& stencilButton, Controls::InkToolbarStencilKind kind);
        void HideAllStencils(Controls::InkToolbarStencilButton const& stencilButton);
        void ShowLastSelectedStencil(Controls::InkToolbarStencilButton const& stencilButton);
        bool IsAnyStencilVisible(winrt::Windows::UI::Input::Inking::InkPresenter const& inkPresenter, Controls::InkToolbarStencilKind& kind);
        winrt::Windows::UI::Input::Inking::InkPresenterStencilKind GetShowingStencilKind();

        // Tool state.
        void ApplyToolStateToInkCanvas();
        void UpdateInkDrawingAttributes(Controls::InkToolbarToolButton const& toolButton);
        bool IsCustomDry();
        void SelectMostRecentNonEraserTool();
        void ClearAllStrokes();

        Controls::InkPresenter GetInkPresenter();

        // ---- State ----
        std::unique_ptr<InkButtonManager> m_buttonManager;
        std::vector<TrackedChild> m_childrenMirror;
        // Strong hold for auto-populated buttons. UWP's InkButtonManager keeps these via TrackerPtr (strong);
        // the lift InkButtonManager stores weak_ref, so the container roots them here to prevent collection
        // before the template's Panel adopts them.
        std::vector<TrackedChild> m_autoPopulatedButtons;
        bool m_autoPopulated = false;
        bool m_childrenDirty = true;
        bool m_widthFocused{};
        struct PenCallbacks
        {
            weak_ref<Controls::InkToolbarPenButton> button;
            int64_t brush{}, width{}, custom{};
        };
        std::vector<PenCallbacks> m_penCallbacks;

        void ReportUsageTelemetry() noexcept;
        InkTelemetry::ToolbarState m_telemetryState;
        Xaml::FrameworkElement::Unloaded_revoker m_unloadedRevoker{};

        // Tracks an open L3 for as long as it is open (registered for flyout Closed to prune).
        struct OpenFlyout
        {
            Controls::Primitives::FlyoutBase m_flyout{ nullptr };
            Controls::InkToolbarToolButton m_toolButton{ nullptr };
            Controls::InkToolbarMenuButton m_menuButton{ nullptr };
            Controls::InkToolbarPenConfigurationControl m_penL3{ nullptr };
            winrt::event_token m_closedRegistrationToken{};
            winrt::event_token m_openedRegistrationToken{};
        };
        void ShowFlyout(OpenFlyout const&, Xaml::FrameworkElement const&);
        std::vector<OpenFlyout> m_openFlyouts;


        bool m_configuredStencilButtonIntoToggleMode = false;

        // Lift adaptation: UWP read stencil state back from InkPresenterInternal::GetStencils, which the lift
        // cannot reach, so SetStencilVisibility records the on-canvas stencil state here for the read-backs.
        bool m_rulerVisible = false;
        bool m_protractorVisible = false;

        // Most-recently selected non-eraser tool (restored after "Clear all").
        winrt::weak_ref<Controls::InkToolbarToolButton> m_mostRecentNonEraserTool;

        winrt::Windows::Foundation::Collections::IObservableVector<Xaml::DependencyObject>::VectorChanged_revoker m_childrenChanged{};
    };
}
