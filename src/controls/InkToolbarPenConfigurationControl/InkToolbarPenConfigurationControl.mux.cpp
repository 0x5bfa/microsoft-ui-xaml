// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/InkToolbarPenConfigurationControl/InkToolbarPenConfigurationControl.mux.h"
#include "controls/InkToolbar/InkToolbar.mux.h"
#include "controls/InkToolbarPenButton/InkToolbarPenButton.mux.h"
#include <winrt/Microsoft.UI.Xaml.Shapes.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Sample-stroke coordinates for the pen-flyout preview (ported from UWP c_previewStrokeCoordinates):
    // 103 (x,y) points describing a gently curved stroke, drawn in the current pen color + width.
    static constexpr float s_previewStrokeCoordinates[] = {
        24.0f,28.5f,            26.175271f,26.452467f,  28.468156f,24.57762f,   30.860594f, 22.862812f, 33.253032f, 21.148004f,
        35.745021f,19.593234f,  38.3185f,18.185855f,    40.891979f,16.778476f,  43.546946f,15.518487f,  46.26534f,14.39324f,
        48.983733f,13.267993f,  51.765552f,12.277489f,  54.592735f,11.409078f,  57.419917f,10.540668f,  60.292463f,9.794352f,
        63.192308f,9.1574822f,  66.092153f,8.5206123f,  69.019299f,7.9931887f,  71.955681f,7.5625631f,  74.892063f,7.1319376f,
        77.837682f,6.7981102f,  80.774476f,6.5484328f,  83.711269f,6.2987555f,  86.639236f,6.1332282f,  89.540314f,6.0392029f,
        92.12168f,5.9271775f,   94.691318f,5.9313799f,  97.248453f,6.040089f,   99.805587f,6.1487981f,  102.35022f,6.3620141f,
        104.88157f,6.668016f,   107.41293f,6.974018f,   109.931f,7.3728059f,    112.43502f,7.852659f,   114.93904f,8.332512f,
        117.42901f,8.8934302f,  119.90414f,9.5236926f,  122.37928f,10.153955f,  124.83959f,10.853562f,  127.28429f,11.610792f,
        129.72899f,12.368022f,  132.15809f,13.182876f,  134.57081f,14.043632f,  136.98352f,14.904388f,  139.37986f,15.811047f,
        141.75904f,16.751888f,  144.13822f,17.692728f,  146.50025f,18.667751f,  148.84434f,19.665234f,  150.92055f,20.558561f,
        153.02009f,21.393996f,  155.13997f,22.171709f,  157.25986f,22.949423f,  159.40009f,23.669414f,  161.55771f,24.331854f,
        163.71533f,24.994294f,  165.89033f,25.599182f,  168.07973f,26.146689f,  170.26914f,26.694195f,  172.47295f,27.184321f,
        174.6882f,27.617235f,   176.90346f,28.050149f,  179.13015f,28.425851f,  181.3653f,28.744513f,   183.60046f,29.063175f,
        185.84408f,29.324795f,  188.0932f,29.529545f,   190.34231f,29.734295f,  192.59692f,29.882174f,  194.85406f,29.973352f,
        197.11119f,30.06453f,   199.37085f,30.099008f,  201.63006f,30.076955f,  203.88927f,30.054901f,  206.14803f,29.976318f,
        208.40338f,29.841374f,  210.65872f,29.70643f,   212.91064f,29.515126f,  215.15617f,29.267631f,  219.64724f,28.772643f,
        224.11274f,28.052893f,  228.52891f,27.109745f,  230.73699f,26.638171f,  232.93274f,26.110747f,  235.11319f,25.527643f,
        237.29363f,24.94454f,   239.45877f,24.305756f,  241.60564f,23.611464f,  243.7525f,22.917171f,   245.88109f,22.167369f,
        247.98843f,21.362228f,  250.09577f,20.557087f,  252.18187f,19.696606f,  254.24374f,18.780957f,  257.44071f,17.278777f,
        260.5682f,15.598548f,   263.55223f,13.698859f,  265.04425f,12.749015f,  266.50041f,11.744305f,  267.91145f,10.679554f,
        269.32249f,9.6148034f,  270.68842f,8.4900108f,  272.0f,7.3f };
    static constexpr double c_previewStrokeMargin = 10.0;

    InkToolbarPenConfigurationControl::~InkToolbarPenConfigurationControl()
    {
        DetachTemplateHandlers();
    }

    // The host can reapply a template while its old parts are still alive.
    void InkToolbarPenConfigurationControl::DetachTemplateHandlers()
    {
        try
        {
            m_paletteChange.revoke();
            m_swatches = nullptr;
            m_colorButtons.clear();
            if (auto colorPicker = m_colorPicker.get())
            {
                if (m_colorPickerPointerPressedEventHandler) { colorPicker.RemoveHandler(Xaml::UIElement::PointerPressedEvent(), m_colorPickerPointerPressedEventHandler); m_colorPickerPointerPressedEventHandler = nullptr; }
                if (m_colorPickerPointerReleasedEventHandler) { colorPicker.RemoveHandler(Xaml::UIElement::PointerReleasedEvent(), m_colorPickerPointerReleasedEventHandler); m_colorPickerPointerReleasedEventHandler = nullptr; }
                if (m_colorPickerKeyDownEventHandler) { colorPicker.RemoveHandler(Xaml::UIElement::KeyDownEvent(), m_colorPickerKeyDownEventHandler); m_colorPickerKeyDownEventHandler = nullptr; }
                if (m_colorPickerGotFocusToken) { colorPicker.GotFocus(m_colorPickerGotFocusToken); m_colorPickerGotFocusToken = {}; }
                if (m_containerContentChangingToken) { colorPicker.ContainerContentChanging(m_containerContentChangingToken); m_containerContentChangingToken = {}; }
                if (m_selectionChangedToken)
                {
                    colorPicker.as<Controls::Primitives::Selector>().SelectionChanged(m_selectionChangedToken);
                    m_selectionChangedToken = {};
                }
                if (m_itemsChangedToken)
                {
                    colorPicker.Items().VectorChanged(m_itemsChangedToken);
                    m_itemsChangedToken = {};
                }
            }
            if (auto slider = m_strokeWidthSlider.get())
            {
                auto sliderUI = slider.as<Xaml::UIElement>();
                if (m_widthSliderPointerPressedEventHandler) { sliderUI.RemoveHandler(Xaml::UIElement::PointerPressedEvent(), m_widthSliderPointerPressedEventHandler); m_widthSliderPointerPressedEventHandler = nullptr; }
                if (m_widthSliderPointerReleasedEventHandler) { sliderUI.RemoveHandler(Xaml::UIElement::PointerReleasedEvent(), m_widthSliderPointerReleasedEventHandler); m_widthSliderPointerReleasedEventHandler = nullptr; }
                if (m_widthSliderKeyDownEventHandler) { sliderUI.RemoveHandler(Xaml::UIElement::KeyDownEvent(), m_widthSliderKeyDownEventHandler); m_widthSliderKeyDownEventHandler = nullptr; }
                if (m_widthSliderValueChangedToken) { slider.ValueChanged(m_widthSliderValueChangedToken); m_widthSliderValueChangedToken = {}; }
                if (m_widthSliderGotFocusToken) { slider.as<Xaml::FrameworkElement>().GotFocus(m_widthSliderGotFocusToken); m_widthSliderGotFocusToken = {}; }
            }
            if (auto grid = m_strokePreviewGrid.get())
            {
                if (m_previewGridSizeChangedToken) { grid.SizeChanged(m_previewGridSizeChangedToken); m_previewGridSizeChangedToken = {}; }
            }
            if (m_accessibilitySettings && m_highContrastChangedToken)
            {
                m_accessibilitySettings.HighContrastChanged(m_highContrastChangedToken);
                m_highContrastChangedToken = {};
            }
            m_strokeWidthSlider = nullptr;
            m_colorPicker = nullptr;
            m_previewPath = nullptr;
            m_strokePreviewGrid = nullptr;
        }
        catch (...)
        {
        }
    }

    void InkToolbarPenConfigurationControl::SetBindingData(Controls::InkToolbar const& inkToolbar, Controls::InkToolbarToolButton const& button)
    {
        m_inkToolbar = winrt::make_weak(inkToolbar);

        if (auto penButton = button.try_as<Controls::InkToolbarPenButton>())
        {
            update(PenButtonDescriptor, Source::Local, penButton);
        }

        // Regenerating the item source will change the selected brush index, which triggers UpdatePreview().
        RegenerateItemSource();
    }

    void InkToolbarPenConfigurationControl::OnApplyTemplate()
    {
        auto penButton = PenButton();

        DetachTemplateHandlers();

        ConfigureStrokeWidthSlider(nullptr);
        ConfigureStrokeWidthPreview();
        ConfigureLocalizableElements(nullptr);

        if (penButton)
        {
            ConfigureColorPicker(nullptr);
        }
        else
        {
            // The eraser pen L3 doesn't need the color picker.
            RemoveColorPicker(nullptr);
        }

        ConfigureHighContrast();
        UpdateCurrentFlyoutBackgroundBrush();
        UpdatePreview();
    }

    void InkToolbarPenConfigurationControl::ConfigureColorPicker(Controls::Control const& me)
    {
        UNREFERENCED_PARAMETER(me);

        if (auto swatches = GetTemplateChild(L"PenColorPalette").try_as<Controls::StackPanel>())
        {
            m_swatches = winrt::make_weak(swatches);
            RegenerateItemSource();
            return;
        }
        auto colorPicker = GetTemplateChild(L"PenColorPalette").try_as<Controls::ListViewBase>();
        if (!colorPicker)
        {
            return;
        }

        m_colorPicker = winrt::make_weak(colorPicker);

        // A new palette is being configured; drop item-template caches captured from a previous template so
        // UpdateHighContrast re-reads them from this picker instead of applying the old palette's templates.
        m_originalColorPickerItemTemplate = nullptr;
        m_highContrastColorPickerItemTemplate = nullptr;

        auto selector = colorPicker.as<Controls::Primitives::Selector>();
        m_selectionChangedToken = selector.SelectionChanged(
            Controls::SelectionChangedEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Controls::SelectionChangedEventArgs const& e) { if (auto live = weak.get()) live->OnSelectedItemChanged(s, e); }));

        // An observable palette bound directly can change while the flyout is open. Inserting or removing a color before
        // the selected one moves the picker's SelectedIndex without raising SelectionChanged, so keep the pen's index in
        // step here. (Not while regenerating: the picker resets its selection then and RegenerateItemSource restores it.)
        m_itemsChangedToken = colorPicker.Items().VectorChanged(
            [weak = get_weak()](auto const&, auto const&) { if (auto live = weak.get()) live->OnColorPickerItemsChanged(); });

        m_containerContentChangingToken = colorPicker.ContainerContentChanging(
            winrt::Windows::Foundation::TypedEventHandler<Controls::ListViewBase, Controls::ContainerContentChangingEventArgs>(
                [weak = get_weak()](Controls::ListViewBase const& s, Controls::ContainerContentChangingEventArgs const& e) { if (auto live = weak.get()) live->OnContainerContentChanging(s, e); }));

        m_colorPickerGotFocusToken = colorPicker.GotFocus(
            Xaml::RoutedEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::RoutedEventArgs const& e) { if (auto live = weak.get()) live->OnColorPickerGotFocus(s, e); }));

        m_colorPickerPointerPressedEventHandler = winrt::box_value(Xaml::Input::PointerEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::PointerRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnColorPickerPointerPressed(s, e); }));
        colorPicker.AddHandler(Xaml::UIElement::PointerPressedEvent(), m_colorPickerPointerPressedEventHandler, true);
        m_colorPickerPointerReleasedEventHandler = winrt::box_value(Xaml::Input::PointerEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::PointerRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnColorPickerPointerReleased(s, e); }));
        colorPicker.AddHandler(Xaml::UIElement::PointerReleasedEvent(), m_colorPickerPointerReleasedEventHandler, true);
        m_colorPickerKeyDownEventHandler = winrt::box_value(Xaml::Input::KeyEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::KeyRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnColorPickerKeyDown(s, e); }));
        colorPicker.AddHandler(Xaml::UIElement::KeyDownEvent(), m_colorPickerKeyDownEventHandler, true);

        RegenerateItemSource();
    }

    // The PenConfigurationControl has two sliders (pen and eraser). Configure the relevant one, remove the other.
    void InkToolbarPenConfigurationControl::ConfigureStrokeWidthSlider(Controls::Control const& me)
    {
        UNREFERENCED_PARAMETER(me);

        auto penButton = PenButton();
        auto sliderName = penButton ? L"PenStrokeWidthSlider" : L"EraserStrokeWidthSlider";

        auto slider = GetTemplateChild(sliderName).try_as<Controls::Primitives::RangeBase>();
        if (!slider)
        {
            return;
        }

        m_strokeWidthSlider = winrt::make_weak(slider);
        if (penButton)
        {
            slider.Minimum(penButton.MinStrokeWidth());
            slider.Maximum(penButton.MaxStrokeWidth());
            slider.Value(penButton.SelectedStrokeWidth());
        }

        m_widthSliderValueChangedToken = slider.ValueChanged(
            Controls::Primitives::RangeBaseValueChangedEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Controls::Primitives::RangeBaseValueChangedEventArgs const& e) { if (auto live = weak.get()) live->OnStrokeWidthSliderValueChanged(s, e); }));

        auto sliderUI = slider.as<Xaml::UIElement>();
        m_widthSliderGotFocusToken = slider.as<Xaml::FrameworkElement>().GotFocus(
            Xaml::RoutedEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::RoutedEventArgs const& e) { if (auto live = weak.get()) live->OnStrokeWidthSliderGotFocus(s, e); }));

        m_widthSliderPointerPressedEventHandler = winrt::box_value(Xaml::Input::PointerEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::PointerRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnStrokeWidthSliderPointerPressed(s, e); }));
        sliderUI.AddHandler(Xaml::UIElement::PointerPressedEvent(), m_widthSliderPointerPressedEventHandler, true);
        m_widthSliderPointerReleasedEventHandler = winrt::box_value(Xaml::Input::PointerEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::PointerRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnStrokeWidthSliderPointerReleased(s, e); }));
        sliderUI.AddHandler(Xaml::UIElement::PointerReleasedEvent(), m_widthSliderPointerReleasedEventHandler, true);
        m_widthSliderKeyDownEventHandler = winrt::box_value(Xaml::Input::KeyEventHandler([weak = get_weak()](winrt::Windows::Foundation::IInspectable const& s, Xaml::Input::KeyRoutedEventArgs const& e) { if (auto live = weak.get()) live->OnStrokeWidthKeyDown(s, e); }));
        sliderUI.AddHandler(Xaml::UIElement::KeyDownEvent(), m_widthSliderKeyDownEventHandler, true);

        // Remove the other slider from the root grid.
        auto sliderToRemoveName = (!penButton) ? L"PenStrokeWidthSlider" : L"EraserStrokeWidthSlider";
        auto sliderToRemove = GetTemplateChild(sliderToRemoveName).try_as<Xaml::UIElement>();
        if (auto rootGrid = GetTemplateChild(L"RootElement").try_as<Controls::Panel>())
        {
            if (sliderToRemove)
            {
                uint32_t index = 0;
                if (rootGrid.Children().IndexOf(sliderToRemove, index))
                {
                    rootGrid.Children().RemoveAt(index);
                }
            }
        }
    }

    void InkToolbarPenConfigurationControl::ConfigureLocalizableElements(Controls::Control const& me)
    {
        UNREFERENCED_PARAMETER(me);

        // An older app-local PRI may not contain the new strings. Keep the template defaults in that case.
        auto tryGetString = [](std::wstring_view name) -> winrt::hstring
        {
            try
            {
                return ink::String(name);
            }
            catch (winrt::hresult_error const& e)
            {
                ink::Log(e.code(), L"pen flyout string lookup");
                return {};
            }
        };

        if (auto colorsTitle = GetTemplateChild(L"PenColorPaletteTitle").try_as<Controls::TextBlock>())
        {
            if (auto text = tryGetString(L"InkToolbarPenConfigurationColorsLabel"); !text.empty())
            {
                colorsTitle.Text(text);
            }
        }

        // The palette GridView is otherwise anonymous, so Narrator never announces that a colour list is
        // present; name it with the same "Colors" string so it is exposed as a labelled group.
        if (auto palette = GetTemplateChild(L"PenColorPalette").try_as<Xaml::UIElement>())
        {
            if (auto text = tryGetString(L"InkToolbarPenConfigurationColorsLabel"); !text.empty())
            {
                Automation::AutomationProperties::SetName(palette, text);
            }
        }

        if (auto sizeTitle = GetTemplateChild(L"PenStrokeWidthTitle").try_as<Controls::TextBlock>())
        {
            if (auto text = tryGetString(L"InkToolbarPenConfigurationSizeLabel"); !text.empty())
            {
                sizeTitle.Text(text);
            }
        }

        // Narrator announces the slider value with no name unless this is set, so "3" is read with no hint
        // that it is the pen size. The slider's own peer folds the min/max range onto this base name.
        if (auto slider = GetTemplateChild(L"PenStrokeWidthSlider"))
        {
            if (auto text = tryGetString(L"InkToolbarPenConfigurationSizeSliderName"); !text.empty())
            {
                Automation::AutomationProperties::SetName(slider, text);
            }
        }

        if (auto text = tryGetString(L"InkToolbarNonSolidColorName"); !text.empty())
        {
            m_nonSolidColorString = text;
        }
    }

    void InkToolbarPenConfigurationControl::RemoveColorPicker(Controls::Control const& me)
    {
        UNREFERENCED_PARAMETER(me);

        auto colorPickerTitle = GetTemplateChild(L"PenColorPaletteTitle").try_as<Xaml::UIElement>();
        auto colorPicker = GetTemplateChild(L"PenColorPalette").try_as<Xaml::UIElement>();

        if (auto rootGrid = GetTemplateChild(L"RootElement").try_as<Controls::Panel>())
        {
            auto children = rootGrid.Children();
            uint32_t index = 0;
            if (colorPickerTitle && children.IndexOf(colorPickerTitle, index)) { children.RemoveAt(index); }
            if (colorPicker && children.IndexOf(colorPicker, index)) { children.RemoveAt(index); }
        }
    }

    // ItemsSource only accepts IInspectable collections; a plain IVector<Brush> (e.g. single_threaded_vector, or an
    // app-supplied palette) fails with E_INVALIDARG. UWP wrapped the palette in a BindableVector; we do the same when needed.
    void InkToolbarPenConfigurationControl::RegenerateItemSource()
    {
        auto colorPicker = m_colorPicker.get();
        if (!colorPicker && !m_swatches.get()) return;

        auto button = PenButton();
        winrt::Windows::Foundation::Collections::IVector<Xaml::Media::Brush> palette{ nullptr };
        if (button)
        {
            if (IsHighContrast())
            {
                int hcAdjust = 0; // UseSystemColorsWhenNecessary
                if (auto toolbar = m_inkToolbar.get())
                {
                    hcAdjust = winrt::get_self<InkToolbar>(toolbar)->GetHighContrastAdjustmentValue();
                }
                palette = winrt::get_self<InkToolbarPenButton>(button)->GetHighContrastPalette(hcAdjust);
            }
            if (!palette)
            {
                palette = button.Palette();
            }
        }

        if (auto swatches = m_swatches.get())
        {
            PopulateSwatches(swatches, palette);
            return;
        }
        if (!palette)
        {
            colorPicker.ItemsSource(nullptr);
            return;
        }

        // Setting the items source triggers SelectionChanged; suppress preview updates during regeneration.
        m_regeneratingItemSource = true;
        // Bind directly when ItemsSource accepts the collection as is (IIterable<IInspectable> or IBindableIterable), so
        // live changes to an observable palette keep showing. Only a plain IVector<Brush> is copied.
        if (palette.try_as<winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable>>() ||
            palette.try_as<Xaml::Interop::IBindableIterable>())
        {
            colorPicker.ItemsSource(palette);
        }
        else
        {
            auto bindablePalette = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
            for (auto const& brush : palette)
            {
                bindablePalette.Append(brush);
            }
            colorPicker.ItemsSource(bindablePalette);
        }

        auto selector = colorPicker.as<Controls::Primitives::Selector>();
        int selectedIndex = button.SelectedBrushIndex();
        uint32_t paletteEntryCount = palette.Size();

        if (selectedIndex == -1 || (selectedIndex >= 0 && static_cast<uint32_t>(selectedIndex) < paletteEntryCount))
        {
            m_regeneratingItemSource = true;
            selector.SelectedIndex(selectedIndex);
        }

        m_regeneratingItemSource = false;
    }

    void InkToolbarPenConfigurationControl::OnColorPickerItemsChanged()
    {
        if (m_regeneratingItemSource)
        {
            return;
        }
        auto colorPicker = m_colorPicker.get();
        auto button = PenButton();
        if (!colorPicker || !button)
        {
            return;
        }
        const int selectedIndex = colorPicker.as<Controls::Primitives::Selector>().SelectedIndex();
        if (selectedIndex >= 0 && selectedIndex != button.SelectedBrushIndex())
        {
            // The selected color moved; this re-reads SelectedBrush from the palette at the new index.
            button.SelectedBrushIndex(selectedIndex);
        }
    }

    void InkToolbarPenConfigurationControl::OnSelectedItemChanged(winrt::Windows::Foundation::IInspectable const& sender, Controls::SelectionChangedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);

        if (auto colorPicker = m_colorPicker.get())
        {
            auto selector = colorPicker.as<Controls::Primitives::Selector>();
            int selectedIndex = selector.SelectedIndex();

            if (auto button = PenButton())
            {
                if (selectedIndex >= 0)
                {
                    button.SelectedBrushIndex(selectedIndex);
                }
            }
        }

        if (!m_regeneratingItemSource)
        {
            UpdatePreview();
        }
    }

    void InkToolbarPenConfigurationControl::OnStrokeWidthSliderValueChanged(winrt::Windows::Foundation::IInspectable const& sender, Controls::Primitives::RangeBaseValueChangedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        if (auto button = PenButton(); button && !AreSame(args.NewValue(), button.SelectedStrokeWidth()))
            button.SelectedStrokeWidth(args.NewValue());
        UpdatePreview();
    }

    // Attach accessibility info (color name) to the palette items.
    void InkToolbarPenConfigurationControl::OnContainerContentChanging(Controls::ListViewBase const& sender, Controls::ContainerContentChangingEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);

        winrt::hstring colorText;
        winrt::hstring automationId;
        if (auto brush = args.Item().try_as<Xaml::Media::SolidColorBrush>())
        {
            bool isGenericFormat = false;
            auto color = brush.Color();
            colorText = m_colorNames.GetColorName(color, isGenericFormat);
            // AutomationId must be stable across languages, so derive it from the color, not the localized name.
            wchar_t buffer[16];
            swprintf_s(buffer, L"Color_%02X%02X%02X", color.R, color.G, color.B);
            automationId = buffer;
        }
        else
        {
            colorText = m_nonSolidColorString;
            automationId = L"NonSolidColor";
        }

        if (auto container = args.ItemContainer())
        {
            Controls::ToolTipService::SetToolTip(container, winrt::box_value(colorText));
            Automation::AutomationProperties::SetName(container, colorText);
            Automation::AutomationProperties::SetAutomationId(container, automationId);
        }
    }

    void InkToolbarPenConfigurationControl::OnColorPickerGotFocus(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);

        bool setMode = m_setMode;
        m_setMode = false;

        if (setMode)
        {
            if (auto toolbar = m_inkToolbar.get())
            {
                winrt::get_self<InkToolbar>(toolbar)->OnPenL3ColorPickerGotFocus();
            }
        }
        // UWP Refocus(ExternalActorMode::InkColor) dropped - dial unavailable.
    }

    void InkToolbarPenConfigurationControl::OnStrokeWidthSliderGotFocus(winrt::Windows::Foundation::IInspectable const& sender, Xaml::RoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);

        bool setMode = m_setMode;
        m_setMode = false;

        if (setMode)
        {
            if (auto toolbar = m_inkToolbar.get())
            {
                winrt::get_self<InkToolbar>(toolbar)->OnPenL3StrokeWidthGotFocus();
            }
        }
    }

    // A pointer press in the L3 means the user intentionally changed the mode; allow the toolbar to set it.
    void InkToolbarPenConfigurationControl::OnL3PointerPressed()
    {
        m_setMode = true;
    }

    // A pointer release commits the change and dismisses the L3.
    void InkToolbarPenConfigurationControl::OnL3PointerReleased(bool isColor)
    {
        bool setMode = m_setMode;
        m_setMode = false;

        if (auto toolbar = m_inkToolbar.get())
        {
            auto self = winrt::get_self<InkToolbar>(toolbar);
            if (setMode)
            {
                if (isColor) { self->OnPenL3ColorPickerGotFocus(); }
                else { self->OnPenL3StrokeWidthGotFocus(); }
            }

            // UWP dismisses for both controls, but a click on the size slider is an adjustment, not a
            // final choice: dismissing there makes the slider unreachable via Voice Access "show numbers"
            // and forces a reopen per increment. Picking a color stays a commit, so it still dismisses.
            if (isColor)
            {
                self->DismissL3(this->self().as<Controls::InkToolbarPenConfigurationControl>());
            }
        }
    }

    void InkToolbarPenConfigurationControl::OnColorPickerPointerPressed(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);
        OnL3PointerPressed();
    }

    void InkToolbarPenConfigurationControl::OnColorPickerPointerReleased(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);
        OnL3PointerReleased(true);
    }

    void InkToolbarPenConfigurationControl::OnColorPickerKeyDown(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        OnL3KeyDown(args);
    }

    void InkToolbarPenConfigurationControl::OnStrokeWidthSliderPointerPressed(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);
        OnL3PointerPressed();
    }

    void InkToolbarPenConfigurationControl::OnStrokeWidthSliderPointerReleased(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::PointerRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(args);
        OnL3PointerReleased(false);
    }

    void InkToolbarPenConfigurationControl::OnStrokeWidthKeyDown(winrt::Windows::Foundation::IInspectable const& sender, Xaml::Input::KeyRoutedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        OnL3KeyDown(args);
    }

    // UWP OnL3KeyDown: Tab means the user is moving between the color and size sections of the flyout, so the
    // toolbar is allowed to change mode; Enter commits the choice and dismisses the flyout. Without these the
    // flyout can be reached by keyboard but never committed or closed from it.
    void InkToolbarPenConfigurationControl::OnL3KeyDown(Xaml::Input::KeyRoutedEventArgs const& args)
    {
        switch (args.Key())
        {
        case winrt::Windows::System::VirtualKey::Tab:
            m_setMode = true;
            break;

        case winrt::Windows::System::VirtualKey::Enter:
            if (auto toolbar = m_inkToolbar.get())
            {
                winrt::get_self<InkToolbar>(toolbar)->DismissL3(this->self().as<Controls::InkToolbarPenConfigurationControl>());
            }
            break;

        default:
            break;
        }
    }

    void InkToolbarPenConfigurationControl::SetFocusToSelectedColor(Xaml::FocusState focusState)
    {
        if (auto button = PenButton(); button && !m_colorButtons.empty())
        {
            auto index = std::clamp(button.SelectedBrushIndex(), 0, static_cast<int>(m_colorButtons.size() - 1));
            if (auto target = m_colorButtons[index].get()) target.Focus(focusState);
            return;
        }
        auto colorPicker = m_colorPicker.get();
        if (!colorPicker)
        {
            return;
        }

        if (colorPicker.Items().Size() > 0)
        {
            auto selector = colorPicker.as<Controls::Primitives::Selector>();
            auto item = selector.SelectedItem();
            if (auto container = colorPicker.ContainerFromItem(item).try_as<Controls::Control>())
            {
                container.Focus(focusState);
            }
        }
    }

    void InkToolbarPenConfigurationControl::SetFocusToWidthSlider(Xaml::FocusState focusState)
    {
        if (auto slider = m_strokeWidthSlider.get())
        {
            slider.as<Controls::Control>().Focus(focusState);
        }
    }

    void InkToolbarPenConfigurationControl::AdvanceColorSelection(bool forward)
    {
        if (auto button = PenButton(); button && !m_colorButtons.empty())
        {
            int count = static_cast<int>(m_colorButtons.size());
            button.SelectedBrushIndex((button.SelectedBrushIndex() + (forward ? 1 : count - 1)) % count);
            SetFocusToSelectedColor(Xaml::FocusState::Keyboard);
            UpdatePreview();
            return;
        }
        auto colorPicker = m_colorPicker.get();
        if (!colorPicker)
        {
            return;
        }

        colorPicker.as<Controls::Control>().Focus(Xaml::FocusState::Keyboard);

        uint32_t itemCount = colorPicker.Items().Size();
        if (itemCount > 0)
        {
            auto selector = colorPicker.as<Controls::Primitives::Selector>();
            int selectedIndex = selector.SelectedIndex();

            if (forward)
            {
                selectedIndex = (selectedIndex + 1) % static_cast<int>(itemCount);
            }
            else
            {
                selectedIndex = (0 == selectedIndex) ? static_cast<int>(itemCount) - 1 : (selectedIndex - 1);
            }

            selector.SelectedIndex(selectedIndex);
        }
    }

    bool InkToolbarPenConfigurationControl::AreSame(double a, double b)
    {
        return std::fabs(a - b) < 0.1;
    }

    bool InkToolbarPenConfigurationControl::AdvanceStrokeWidthSelection(bool forward)
    {
        bool generateHaptics = false;

        if (auto slider = m_strokeWidthSlider.get())
        {
            slider.as<Controls::Control>().Focus(Xaml::FocusState::Keyboard);

            double minValue = slider.Minimum();
            double maxValue = slider.Maximum();
            double value = slider.Value();

            double newValue = forward ? (std::min)(maxValue, value + 1.0) : (std::max)(minValue, value - 1.0);

            // Disable haptics at either end.
            generateHaptics = (!AreSame(newValue, minValue)) && (!AreSame(newValue, maxValue));

            slider.Value(newValue);
        }

        return generateHaptics;
    }

    // Lightweight 2D pen-flyout preview: a Path (sample stroke) whose color + thickness track the current pen.
    // UWP hosted a live mini-InkPresenter here (IInkPresenterHost/ElementCompositionPreview), which the lift
    // does not surface; a Path gives the same "changes with color/size" affordance.
    void InkToolbarPenConfigurationControl::ConfigureStrokeWidthPreview()
    {
        namespace mux = winrt::Microsoft::UI::Xaml;

        auto canvas = GetTemplateChild(L"StrokePreviewCanvas").try_as<mux::Controls::Canvas>();
        auto grid = GetTemplateChild(L"StrokePreviewGrid").try_as<mux::Controls::Grid>();
        if (!canvas || !grid)
        {
            return;
        }
        // OnApplyTemplate can run again on the same canvas; drop the previous sample stroke first.
        canvas.Children().Clear();
        m_strokePreviewGrid = winrt::make_weak(grid);

        auto figure = mux::Media::PathFigure();
        figure.StartPoint(winrt::Windows::Foundation::Point{
            s_previewStrokeCoordinates[0], s_previewStrokeCoordinates[1] });

        auto segment = mux::Media::PolyLineSegment();
        auto points = segment.Points();
        float minX = s_previewStrokeCoordinates[0];
        float maxX = minX;
        float minY = s_previewStrokeCoordinates[1];
        float maxY = minY;
        for (size_t i = 2; i < _countof(s_previewStrokeCoordinates); i += 2)
        {
            const float x = s_previewStrokeCoordinates[i];
            const float y = s_previewStrokeCoordinates[i + 1];
            points.Append(winrt::Windows::Foundation::Point{ x, y });
            minX = std::min(minX, x);
            maxX = std::max(maxX, x);
            minY = std::min(minY, y);
            maxY = std::max(maxY, y);
        }
        figure.Segments().Append(segment);

        auto geometry = mux::Media::PathGeometry();
        geometry.Figures().Append(figure);

        auto path = mux::Shapes::Path();
        path.Data(geometry);
        path.StrokeStartLineCap(mux::Media::PenLineCap::Round);
        path.StrokeEndLineCap(mux::Media::PenLineCap::Round);
        path.StrokeLineJoin(mux::Media::PenLineJoin::Round);
        path.RenderTransform(mux::Media::TranslateTransform());
        canvas.Children().Append(path);
        m_previewPath = winrt::make_weak(path);

        m_previewGeometryBounds = winrt::Windows::Foundation::Rect{
            minX, minY, maxX - minX, maxY - minY };

        m_previewGridSizeChangedToken = grid.SizeChanged({ get_weak(), &InkToolbarPenConfigurationControl::OnPreviewGridSizeChanged });

        UpdatePreview();
    }

    // Push the current pen color + width onto the preview stroke; highlighter renders translucent.
    void InkToolbarPenConfigurationControl::UpdatePreview()
    {
        auto path = m_previewPath.get();
        if (!path)
        {
            return;
        }

        auto button = PenButton();
        winrt::Windows::UI::Color color{};
        double width = 0.0;
        bool haveValues = false;

        // In high contrast the palette is swapped for the contrast-filtered one, so the selected swatch - not
        // the toolbar's drawing attributes - is what the flyout is actually showing. Using the attributes here
        // paints the preview in a color that is not in the palette, which on a high-contrast background can be
        // the same color as the background and so invisible.
        if (button && IsHighContrast())
        {
            if (auto brush = button.SelectedBrush().try_as<Xaml::Media::SolidColorBrush>())
            {
                color = brush.Color();
                width = button.SelectedStrokeWidth();
                haveValues = true;
            }
        }

        if (!haveValues)
        {
            if (auto toolbar = m_inkToolbar.get())
            {
                if (auto attributes = toolbar.InkDrawingAttributes())
                {
                    color = attributes.Color();
                    width = attributes.Size().Width;
                    haveValues = true;
                }
            }
        }

        // OnApplyTemplate runs before SetBindingData hands over the toolbar, so without this fallback the
        // sample stroke stays unpainted until the color or width is changed.
        if (!haveValues && button)
        {
            if (auto brush = button.SelectedBrush().try_as<Xaml::Media::SolidColorBrush>())
            {
                color = brush.Color();
            }
            width = button.SelectedStrokeWidth();
            haveValues = true;
        }

        if (!haveValues)
        {
            return;
        }

        path.Stroke(Xaml::Media::SolidColorBrush(color));
        path.StrokeThickness(width);
        path.Opacity((button && button.try_as<Controls::InkToolbarHighlighterButton>()) ? 0.5 : 1.0);

        PositionPreviewStroke();
    }

    // Center the sample stroke in the preview canvas, sizing the canvas for the widest stroke so the layout
    // does not jump while the width slider is dragged.
    void InkToolbarPenConfigurationControl::PositionPreviewStroke()
    {
        auto path = m_previewPath.get();
        auto canvas = GetTemplateChild(L"StrokePreviewCanvas").try_as<Controls::Canvas>();
        auto grid = m_strokePreviewGrid.get();
        if (!path || !canvas || !grid)
        {
            return;
        }

        double maxThickness = path.StrokeThickness();
        if (auto button = PenButton())
        {
            maxThickness = std::max(maxThickness, button.MaxStrokeWidth());
        }

        const double canvasHeight = m_previewGeometryBounds.Height + maxThickness + c_previewStrokeMargin;
        canvas.Height(canvasHeight);

        double canvasWidth = canvas.ActualWidth();
        if (canvasWidth <= 0.0)
        {
            canvasWidth = grid.ActualWidth();
        }

        if (auto transform = path.RenderTransform().try_as<Xaml::Media::TranslateTransform>())
        {
            const double midY = m_previewGeometryBounds.Y + m_previewGeometryBounds.Height / 2.0;
            transform.Y(canvasHeight / 2.0 - midY);
            if (canvasWidth > 0.0)
            {
                transform.X(0.5 * (canvasWidth - m_previewGeometryBounds.Width) - m_previewGeometryBounds.X);
            }
        }
    }

    void InkToolbarPenConfigurationControl::OnPreviewGridSizeChanged(winrt::Windows::Foundation::IInspectable const& /*sender*/, Xaml::SizeChangedEventArgs const& /*args*/)
    {
        PositionPreviewStroke();
    }

    bool InkToolbarPenConfigurationControl::IsHighContrast() const
    {
        try
        {
            return m_accessibilitySettings && m_accessibilitySettings.HighContrast();
        }
        catch (winrt::hresult_error const& e)
        {
            ink::Log(e.code(), L"high-contrast state query");
            return false;
        }
    }

    // Wire AccessibilitySettings so the color flyout swaps to the high-contrast palette when HC toggles.
    void InkToolbarPenConfigurationControl::ConfigureHighContrast()
    {
        try
        {
            if (!m_accessibilitySettings)
            {
                m_accessibilitySettings = winrt::Windows::UI::ViewManagement::AccessibilitySettings();
            }
            auto dispatcher = DispatcherQueue();
            m_highContrastChangedToken = m_accessibilitySettings.HighContrastChanged(
                [dispatcher, weak = get_weak()](auto const&, auto const&)
                {
                    if (dispatcher) dispatcher.TryEnqueue([weak]()
                    {
                        if (auto live = weak.get()) live->OnHighContrastChanged();
                    });
                });
        }
        catch (winrt::hresult_error const& e)
        {
            ink::Log(e.code(), L"high-contrast monitoring setup");
        }

        // Reflect the current HC state immediately.
        RegenerateItemSource();
        UpdateHighContrast();
    }

    // UWP UpdateHighContrast: in high contrast the swatches switch to a template that outlines each ellipse,
    // so a swatch whose fill matches the flyout background (black on a black high-contrast background) is
    // still distinguishable. The template is declared in the pen flyout's GridView resources.
    void InkToolbarPenConfigurationControl::UpdateHighContrast()
    {
        auto colorPicker = m_colorPicker.get();
        if (!colorPicker)
        {
            return;
        }

        try
        {
            if (!m_originalColorPickerItemTemplate)
            {
                m_originalColorPickerItemTemplate = colorPicker.ItemTemplate();
            }

            if (!m_highContrastColorPickerItemTemplate)
            {
                if (auto resources = colorPicker.Resources())
                {
                    auto key = winrt::box_value(L"HighContrastItemTemplate");
                    if (resources.HasKey(key))
                    {
                        m_highContrastColorPickerItemTemplate = resources.Lookup(key).try_as<Xaml::DataTemplate>();
                    }
                }
            }

            if (IsHighContrast())
            {
                if (m_highContrastColorPickerItemTemplate)
                {
                    colorPicker.ItemTemplate(m_highContrastColorPickerItemTemplate);
                }
            }
            else if (m_originalColorPickerItemTemplate)
            {
                colorPicker.ItemTemplate(m_originalColorPickerItemTemplate);
            }
        }
        catch (winrt::hresult_error const& e)
        {
            ink::Log(e.code(), L"high-contrast palette template swap");
        }
    }

    void InkToolbarPenConfigurationControl::OnHighContrastChanged()
    {
        RegenerateItemSource();
        UpdateHighContrast();
        UpdatePreview();
    }

    void InkToolbarPenConfigurationControl::UpdateCurrentFlyoutBackgroundBrush()
    {
        if (auto preview = m_strokePreviewGrid.get())
        {
            auto brush = Background();
            if (!brush)
            {
                if (auto value = resource(L"FlyoutPresenterBackground"))
                    brush = value->try_as<Media::Brush>();
            }
            preview.Background(brush);
        }
    }

    InkToolbarPenConfigurationControl::Visual InkToolbarPenConfigurationControl::default_content()
    {
        Controls::StackPanel root;
        root.Name(L"RootElement");
        root.Width(320);
        auto addTitle = [&](wchar_t const* name)
        {
            Controls::TextBlock title;
            title.Name(name);
            title.Margin({ 12, 8, 12, 4 });
            root.Children().Append(title);
        };
        if (PenButton())
        {
            addTitle(L"PenColorPaletteTitle");
            Controls::StackPanel colors;
            colors.Name(L"PenColorPalette");
            colors.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
            root.Children().Append(colors);
        }
        addTitle(L"PenStrokeWidthTitle");
        Controls::Grid preview;
        preview.Name(L"StrokePreviewGrid");
        preview.MinHeight(48);
        Controls::Canvas canvas;
        canvas.Name(L"StrokePreviewCanvas");
        canvas.Margin({ 12, 0, 12, 4 });
        preview.Children().Append(canvas);
        root.Children().Append(preview);
        Controls::Primitives::InkToolbarStrokeWidthSlider slider;
        slider.Name(PenButton() ? L"PenStrokeWidthSlider" : L"EraserStrokeWidthSlider");
        slider.Width(296);
        slider.Height(44);
        root.Children().Append(slider);
        return root;
    }

    void InkToolbarPenConfigurationControl::PopulateSwatches(Controls::StackPanel const& panel,
        winrt::Windows::Foundation::Collections::IVector<Media::Brush> const& brushes)
    {
        panel.Children().Clear();
        m_colorButtons.clear();
        m_paletteChange.revoke();
        auto button = PenButton();
        if (!button || !brushes) return;
        if (auto observable = brushes.try_as<ObservablePalette>())
        {
            m_paletteChange = observable.VectorChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto live = weak.get()) live->RegenerateItemSource();
            });
        }
        Controls::StackPanel row{ nullptr };
        for (uint32_t index = 0; index < brushes.Size(); ++index)
        {
            if (index % 10 == 0)
            {
                row = Controls::StackPanel{};
                row.Orientation(Controls::Orientation::Horizontal);
                panel.Children().Append(row);
            }
            auto brush = brushes.GetAt(index);
            Controls::Button tile;
            tile.Width(28);
            tile.Height(28);
            tile.Margin({ 1, 1, 1, 1 });
            tile.Background(brush);
            tile.BorderThickness({ 1, 1, 1, 1 });
            if (static_cast<int>(index) == button.SelectedBrushIndex()) tile.Content(box_value(L"\u2713"));
            bool generic{};
            auto solid = brush.try_as<Media::SolidColorBrush>();
            auto name = solid ? m_colorNames.GetColorName(solid.Color(), generic) : m_nonSolidColorString;
            Automation::AutomationProperties::SetName(tile, name);
            Automation::AutomationProperties::SetAutomationId(tile, L"InkToolbarColor" + to_hstring(index));
            Controls::ToolTipService::SetToolTip(tile, box_value(name));
            tile.GotFocus([weak = get_weak()](auto const&, auto const&)
            {
                if (auto live = weak.get())
                    if (auto owner = live->m_inkToolbar.get())
                        get_self<InkToolbar>(owner)->OnPenL3ColorPickerGotFocus();
            });
            tile.Click([weak = get_weak(), index](auto const&, auto const&)
            {
                if (auto live = weak.get())
                {
                    if (auto pen = live->PenButton()) pen.SelectedBrushIndex(static_cast<int>(index));
                    for (uint32_t i = 0; i < live->m_colorButtons.size(); ++i)
                        if (auto target = live->m_colorButtons[i].get())
                            target.Content(i == index ? box_value(L"\u2713") : nullptr);
                    live->UpdatePreview();
                    live->OnL3PointerReleased(true);
                }
            });
            m_colorButtons.push_back(make_weak(tile));
            row.Children().Append(tile);
        }
    }
}
