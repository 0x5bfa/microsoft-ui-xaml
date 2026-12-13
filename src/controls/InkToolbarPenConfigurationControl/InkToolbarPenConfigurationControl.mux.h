// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "controls/InkToolbar/InkToolbarResources.h"
#include "controls/InkToolbar/InkColorNames.h"
#include <winrt/Microsoft.UI.Xaml.Shapes.h>
#include "Controls.InkToolbarPenConfigurationControl.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarPenConfigurationControl : generated::InkToolbarPenConfigurationControlT<InkToolbarPenConfigurationControl>
    {
        InkToolbarPenConfigurationControl() { initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarPenConfigurationControl>()))); }
        ~InkToolbarPenConfigurationControl();

        // IFrameworkElementOverrides
        void OnApplyTemplate() override;
        Visual default_content() override;

        // Called by InkToolbar to hand the L3 the backpointer + the button whose L3 this is (drives template
        // binding). The UWP one-shot ExternalActor (dial) mode is dropped (dial unavailable in lift).
        void SetBindingData(Controls::InkToolbar const& inkToolbar, Controls::InkToolbarToolButton const& button);

        void SetFocusToSelectedColor(Xaml::FocusState focusState);
        void SetFocusToWidthSlider(Xaml::FocusState focusState);

        void AdvanceColorSelection(bool forward);
        bool AdvanceStrokeWidthSelection(bool forward);

        void UpdateCurrentFlyoutBackgroundBrush();
        void UpdatePreview();

    private:
        void ConfigureColorPicker(Controls::Control const& me);
        void ConfigureStrokeWidthSlider(Controls::Control const& me);
        void ConfigureLocalizableElements(Controls::Control const& me);
        void RemoveColorPicker(Controls::Control const& me);
        void RegenerateItemSource();
        void ConfigureStrokeWidthPreview();
        void PositionPreviewStroke();
        void OnPreviewGridSizeChanged(winrt::Windows::Foundation::IInspectable const& sender, Xaml::SizeChangedEventArgs const& args);
        void ConfigureHighContrast();
        void UpdateHighContrast();
        // Undoes every template-part subscription. OnApplyTemplate can run more than once, and the handlers
        // below are bound to a raw 'this', so they must be revoked before re-wiring or the stale ones dangle.
        void DetachTemplateHandlers();
        bool IsHighContrast() const;
        void OnHighContrastChanged();

        void OnSelectedItemChanged(winrt::Windows::Foundation::IInspectable const& sender, Controls::SelectionChangedEventArgs const& args);
        void OnColorPickerItemsChanged();
        void OnContainerContentChanging(Controls::ListViewBase const& sender, Controls::ContainerContentChangingEventArgs const& args);
        void OnColorPickerGotFocus(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnStrokeWidthSliderGotFocus(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args);
        void OnStrokeWidthSliderValueChanged(winrt::Windows::Foundation::IInspectable const& sender, Controls::Primitives::RangeBaseValueChangedEventArgs const& args);
        void OnColorPickerPointerPressed(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args);
        void OnColorPickerPointerReleased(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args);
        void OnColorPickerKeyDown(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args);
        void OnStrokeWidthSliderPointerPressed(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args);
        void OnStrokeWidthSliderPointerReleased(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args);
        void OnStrokeWidthKeyDown(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args);

        void OnL3PointerPressed();
        void OnL3PointerReleased(bool isColor);
        void OnL3KeyDown(Xaml::Input::KeyRoutedEventArgs const& args);
        static bool AreSame(double a, double b);

        winrt::weak_ref<Controls::InkToolbar> m_inkToolbar;
        InkColorNames m_colorNames;
        winrt::hstring m_nonSolidColorString{ L"Custom color" };
        bool m_regeneratingItemSource = false;
        bool m_setMode = false;

        using ObservablePalette = winrt::Windows::Foundation::Collections::IObservableVector<Media::Brush>;
        void PopulateSwatches(Controls::StackPanel const&, winrt::Windows::Foundation::Collections::IVector<Media::Brush> const&);
        winrt::weak_ref<Controls::StackPanel> m_swatches;
        std::vector<winrt::weak_ref<Controls::Button>> m_colorButtons;
        ObservablePalette::VectorChanged_revoker m_paletteChange{};
        winrt::weak_ref<Controls::ListViewBase> m_colorPicker;
        winrt::weak_ref<Controls::Primitives::RangeBase> m_strokeWidthSlider;

        winrt::event_token m_colorPickerGotFocusToken{};
        winrt::event_token m_widthSliderGotFocusToken{};
        winrt::event_token m_widthSliderValueChangedToken{};
        winrt::event_token m_selectionChangedToken{};
        winrt::event_token m_itemsChangedToken{};
        winrt::event_token m_containerContentChangingToken{};

        winrt::Windows::Foundation::IInspectable m_colorPickerPointerPressedEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_colorPickerPointerReleasedEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_colorPickerKeyDownEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_widthSliderPointerPressedEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_widthSliderPointerReleasedEventHandler{ nullptr };
        winrt::Windows::Foundation::IInspectable m_widthSliderKeyDownEventHandler{ nullptr };

        // Lightweight 2D pen-flyout preview (the UWP live wincomp preview is not portable to the lift).
        winrt::weak_ref<Controls::Grid> m_strokePreviewGrid;
        winrt::weak_ref<Xaml::Shapes::Path> m_previewPath;
        winrt::event_token m_previewGridSizeChangedToken{};
        winrt::Windows::Foundation::Rect m_previewGeometryBounds{ 0, 0, 0, 0 };

        winrt::Windows::UI::ViewManagement::AccessibilitySettings m_accessibilitySettings{ nullptr };
        winrt::event_token m_highContrastChangedToken{};

        // Palette item templates swapped by UpdateHighContrast (UWP m_originalColorPickerItemTemplate /
        // m_highContrastColorPickerItemTemplate). The high-contrast one outlines each swatch.
        Xaml::DataTemplate m_originalColorPickerItemTemplate{ nullptr };
        Xaml::DataTemplate m_highContrastColorPickerItemTemplate{ nullptr };
    };
}
