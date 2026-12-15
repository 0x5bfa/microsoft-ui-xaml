// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarEraserButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarEraserButton : generated::InkToolbarEraserButtonT<InkToolbarEraserButton>
    {
        static bool DefaultIsClearAllVisible() { return true; }
        InkToolbarEraserButton()
        {
            SetToolKind(Controls::InkToolbarTool::Eraser);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarEraserButton>())));
        }

        winrt::hstring GetLocalizedToolName() override
        {
            return ink::String(L"InkToolbarEraserButtonName");
        }

        winrt::hstring GetFlyoutName() override
        {
            return ink::String(L"InkToolbarEraserFlyoutName");
        }

        // UWP keeps the eraser-flyout selection and item visibilities off the public API (they lived on
        // the internal InkToolbarEraserButtonInternal object). Only IsClearAllVisible is a public DP here;
        // the rest is impl-owned state with the same accessor shape the flyout logic already uses.
        enum class EraserKind { Stroke, PrecisionSmall, PrecisionLarge };

        EraserKind SelectedEraser() const noexcept { return m_selectedEraser; }
        void SelectedEraser(EraserKind value)
        {
            if (m_selectedEraser == value) { return; }
            auto oldValue = m_selectedEraser;
            m_selectedEraser = value;
            OnSelectedEraserChanged(oldValue, value);
        }

        bool IsStrokeEraserVisible() const noexcept { return m_isStrokeEraserVisible; }
        void IsStrokeEraserVisible(bool value)
        {
            if (m_isStrokeEraserVisible == value) { return; }
            m_isStrokeEraserVisible = value;
            OnL3ItemsVisibilitiesChanged();
        }

        bool ArePrecisionErasersVisible() const noexcept { return m_arePrecisionErasersVisible; }
        void ArePrecisionErasersVisible(bool value)
        {
            if (m_arePrecisionErasersVisible == value) { return; }
            m_arePrecisionErasersVisible = value;
            OnL3ItemsVisibilitiesChanged();
        }

        // Runs from the base InkToolbarToolButton::OnApplyTemplate via the OnApplyTemplateCore hook.
        void OnApplyTemplateCore() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args);

        // Eraser L3 (flyout) management. NOTE: the eraser flyout content is provided by the XAML template
        // "InkToolbarEraserButtonFlyoutContentTemplate" (named items StrokeEraser/SmallEraser/LargeEraser/
        // ClearAll). Until that template is ported into the lift theme resources, FindChild returns null and

        void OnSelectedEraserChanged(EraserKind oldValue, EraserKind newValue);
        void OnL3ItemsVisibilitiesChanged();
        void PrepareFlyout();
        void SetL3EraserItemCheck(EraserKind kind, bool check);
        bool ShouldShowL3();
        void UpdateFlyoutItemVisuals();
        void SetFocusToSelectedEraser(Xaml::FocusState focusState);
        void AdvanceEraserSelection(bool forward);

    private:
        enum class EraserFlyoutItemKind { StrokeEraser, PrecisionSmallEraser, PrecisionLargeEraser, ClearAll };

        void OnEraserItemChecked(Controls::InkToolbarFlyoutItem const& sender, winrt::Windows::Foundation::IInspectable const& arg);
        void SetupL3(wchar_t const* itemName);
        void ConfigureFlyoutItem(Xaml::DependencyObject const& flyoutContent, EraserFlyoutItemKind kind);
        void UpdateEraserFlyoutItemsSetInfo(Xaml::DependencyObject const& flyoutContent);
        bool GetIsItemVisible(EraserFlyoutItemKind kind);
        static wchar_t const* EraserKindToEraserItemName(EraserKind kind);
        static EraserKind EraserItemNameToEraserKind(std::wstring_view name);
        void OnAccessKeyInvoked(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::AccessKeyInvokedEventArgs const& args);

        EraserKind m_selectedEraser{ EraserKind::Stroke };
        bool m_isStrokeEraserVisible{ false };
        bool m_arePrecisionErasersVisible{ false };

        winrt::event_token m_accessKeyInvokedToken{};
    };
}
