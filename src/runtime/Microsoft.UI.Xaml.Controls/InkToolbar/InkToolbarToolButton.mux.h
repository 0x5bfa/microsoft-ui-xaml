// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarToolButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarToolButton : generated::InkToolbarToolButtonT<InkToolbarToolButton>
    {
        InkToolbarToolButton();

        // IUIElementOverrides / IFrameworkElementOverrides (UWP OnApplyTemplateImpl / OnCreateAutomationPeerImpl).
        Visual default_content() override;
        void OnApplyTemplate() override;
        Automation::Peers::AutomationPeer OnCreateAutomationPeer() override;

        // DP change routing (InkToolbarToolButtonProperties calls this).
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args);

        // Update the button orientation based on the preferred flyout direction.
        void SetButtonDirection(Controls::InkToolbarButtonFlyoutPlacement direction);

        // Parent back-reference (weak; UWP m_parentInkToolbar wrl::WeakRef).
        void SetParentInkToolbar(Controls::InkToolbar const& inkToolbar);
        Controls::InkToolbar GetParentInkToolbar();

        // For the automation peer.
        bool HasL3();
        bool IsL3Open();
        void OpenL3();
        void CloseL3();

        // get_ToolKind (plain read-only property, impl-owned; not a DP).
        Controls::InkToolbarTool ToolKind() { return m_toolKind; }

        // UWP IToolButtonDerived::GetLocalizedToolName: leaf buttons supply their localized tool name;
        // InkToolbarToolButton::OnApplyTemplate applies it as the tooltip + AutomationProperties.Name.
        virtual winrt::hstring GetLocalizedToolName() { return {}; }

        // UWP IToolButtonDerived::GetFlyoutName: leaf buttons supply the accessible name of their
        // attached flyout; InkToolbarToolButton::OnApplyTemplate applies it via AutomationProperties.Name
        // so Narrator announces e.g. "Ballpoint pen flyout" instead of "popup".
        virtual winrt::hstring GetFlyoutName() { return {}; }

    protected:
        void SetToolKind(Controls::InkToolbarTool kind) { m_toolKind = kind; }

        // Derived-class OnApplyTemplate extension point. The generated per-leaf IFrameworkElementOverridesT<D>
        // default forwarder shadows any OnApplyTemplate declared on an *intermediate* impl (e.g. PenButton,
        // EraserButton), so only this deepest base's OnApplyTemplate is dispatched at runtime for a concrete
        // leaf button (Ballpoint/Pencil/Highlighter/Eraser). To reach the intermediate logic we invoke this
        // plain C++ virtual at the end of OnApplyTemplate: ordinary vtable dispatch on the impl object reliably
        // reaches the most-derived override.
        virtual void OnApplyTemplateCore() {}

    private:
        // Pushes IsExtensionGlyphShown / RTL / flyout-direction visual states (UWP UpdateStates).
        void UpdateStates(bool useTransitions);

        winrt::weak_ref<Controls::InkToolbar> m_parentInkToolbar{ nullptr };
        Controls::InkToolbarButtonFlyoutPlacement m_direction{ Controls::InkToolbarButtonFlyoutPlacement::Bottom };

        Controls::InkToolbarTool m_toolKind{ Controls::InkToolbarTool::BallpointPen };
    };
}
