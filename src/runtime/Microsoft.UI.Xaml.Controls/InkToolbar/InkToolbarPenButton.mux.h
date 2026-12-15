// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkColorNames.h"
#include "Controls.InkToolbarPenButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarPenButton : generated::InkToolbarPenButtonT<InkToolbarPenButton>
    {
        InkToolbarPenButton() = default;

        // Populate the default palette when the template is applied. Invoked by
        // InkToolbarToolButton::OnApplyTemplate via the OnApplyTemplateCore hook.
        void OnApplyTemplateCore() override;

        // DP change routing.
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPropertyChanged(Xaml::DependencyPropertyChangedEventArgs const& args);

        // UWP static: stroke width in DIPs from the pen button's SelectedStrokeWidth + Min/Max range.
        static float DetermineStrokeWidth(Controls::InkToolbarPenButton const& penButton);

        // UWP IPenButtonDerived (implemented by concrete leaf pen buttons).
        virtual bool SupportsDynamicStrokeWidthChange() { return true; }
        virtual winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributes();
        virtual std::vector<winrt::Windows::UI::Color> GetColors();

        // High-contrast pen-flyout palette: the normal palette filtered to colors with >=7.0 WCAG contrast
        // vs the system background, plus the system color. Replaces UWP's internal GetHighContrastAdjustedInkColor.
        winrt::Windows::Foundation::Collections::IVector<Xaml::Media::Brush> GetHighContrastPalette(int highContrastAdjustment);
        bool IsHighContrast();

    private:
        // Sets SelectedBrush from the active (normal or high-contrast) palette at the given index (UWP).
        void SetSelectedBrushByIndex(int index);
        // Pushes the selected color name into AutomationProperties.HelpText (UWP UpdatePenButtonHelpText).
        void UpdatePenButtonHelpText();
        static double RelativeLuminance(winrt::Windows::UI::Color const& c);
        static double ContrastRatio(winrt::Windows::UI::Color const& a, winrt::Windows::UI::Color const& b);

        using ObservablePalette = winrt::Windows::Foundation::Collections::IObservableVector<Media::Brush>;
        ObservablePalette::VectorChanged_revoker m_paletteChanged{};
        void OnPaletteChanged(winrt::Windows::Foundation::Collections::IVectorChangedEventArgs const&);
        InkColorNames m_colorNames;
        int m_normalModeBrushIndex{ -1 };
        int m_highContrastModeBrushIndex{ -1 };
        // High-contrast palette (UWP m_highContrastPalette): the contrast-filtered colors shown in HC mode.
        winrt::Windows::Foundation::Collections::IVector<Xaml::Media::Brush> m_highContrastPalette{ nullptr };
        winrt::Windows::UI::ViewManagement::AccessibilitySettings m_accessibilitySettings{ nullptr };
    };
}
