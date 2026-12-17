// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/CheckBox/CheckBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RadioButton/RadioButton.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/CheckBoxAutomationPeer/CheckBoxAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RadioButtonAutomationPeer/RadioButtonAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using Toggle = Primitives::implementation::ToggleButton;
    using Events = Automation::Peers::AutomationEvents;

    static Xaml::UIElement choice_content(Toggle& button, bool radio)
    {
        if (auto current = button.visual.get()) return current;

        Controls::StackPanel panel;
        panel.Name(L"RootGrid");
        get_self<Xaml::implementation::FrameworkElement>(panel.as<Xaml::FrameworkElement>())->scopeRoot = true;
        panel.Orientation(Controls::Orientation::Horizontal);
        panel.Spacing(8);
        panel.VerticalAlignment(Xaml::VerticalAlignment::Center);

        Controls::Border mark;
        mark.Name(radio ? L"OuterEllipse" : L"CheckBoxRectangle");
        mark.Width(20);
        mark.Height(20);
        mark.VerticalAlignment(Xaml::VerticalAlignment::Center);
        double radius = radio ? 10. : 4.;
        mark.CornerRadius({ radius, radius, radius, radius });
        mark.BorderThickness({ 1, 1, 1, 1 });
        Controls::TextBlock glyph;
        glyph.Name(radio ? L"CheckGlyphRadio" : L"CheckGlyph");
        glyph.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
        glyph.VerticalAlignment(Xaml::VerticalAlignment::Center);
        glyph.FontSize(14);
        mark.Child(glyph);
        panel.Children().Append(mark);

        Controls::ContentPresenter content;
        content.Name(L"ContentPresenter");
        content.VerticalAlignment(Xaml::VerticalAlignment::Center);
        button.template_binding(content, Controls::ContentPresenter::ContentTemplateProperty(), Toggle::ContentTemplateProperty());
        button.template_binding(content, Controls::ContentPresenter::ContentTemplateSelectorProperty(), Toggle::ContentTemplateSelectorProperty());
        button.template_binding(content, Controls::ContentPresenter::ContentProperty(), Toggle::ContentProperty());
        button.template_binding(content, Controls::ContentPresenter::ForegroundProperty(), Toggle::ForegroundProperty());
        panel.Children().Append(content);
        return panel;
    }

    static void choice_state(Toggle& button, bool radio, bool transitions)
    {
        button.stateDirty = false;
        if (!button.applied) return;
        auto control = button.self().as<Controls::Control>();
        auto checked = button.IsChecked();
        auto state = !checked ? L"Indeterminate" : checked.Value() ? L"Checked" : L"Unchecked";
        auto interaction = !button.enabled() ? L"Disabled" : button.IsPressed() ? L"Pressed" :
            button.IsPointerOver() ? L"PointerOver" : L"Normal";
        if (!button.Template())
        {
            auto mark = button.GetTemplateChild(radio ? L"OuterEllipse" : L"CheckBoxRectangle").try_as<Controls::Border>();
            if (!mark) return;
            using Color = winrt::Windows::UI::Color;
            bool selected = !checked || checked.Value();
            auto accent = Media::SolidColorBrush(Color{ 255, 0, 103, 192 });
            auto border = button.BorderBrush();
            if (!border) border = Media::SolidColorBrush(Color{ 255, 120, 120, 120 });
            mark.BorderBrush(selected ? accent : border);
            mark.Background(selected ? accent : button.Background());
            mark.Opacity(!button.enabled() ? .4 : button.IsPressed() ? .68 : button.IsPointerOver() ? .87 : 1.);
            auto glyph = mark.Child().as<Controls::TextBlock>();
            glyph.Foreground(Media::SolidColorBrush(Color{ 255, 255, 255, 255 }));
            glyph.Text(!checked ? L"\u2212" : !selected ? L"" : radio ? L"\u25cf" : L"\u2713");
            return;
        }
        // CheckBox also supports templates with separate interaction and check groups.
        if (radio || !VisualStateManager::GoToState(control, hstring(state) + interaction, transitions))
        {
            VisualStateManager::GoToState(control, interaction, transitions);
            VisualStateManager::GoToState(control, state, transitions);
        }
        auto focus = button.FocusState();
        VisualStateManager::GoToState(control, !button.enabled() || focus == Xaml::FocusState::Unfocused ?
            L"Unfocused" : focus == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused", transitions);
    }

    static void choice_defaults(Toggle& value)
    {
        value.initialize(Toggle::MinWidthDescriptor, box_value(120.));
        value.initialize(Toggle::MinHeightDescriptor, box_value(32.));
        value.initialize(Toggle::HorizontalAlignmentDescriptor, box_value(Xaml::HorizontalAlignment::Left));
        value.initialize(Toggle::VerticalAlignmentDescriptor, box_value(Xaml::VerticalAlignment::Center));
    }

    CheckBox::CheckBox() { choice_defaults(*this); }
#define WINUI_XAML_CHECKBOX_1
#include "xaml/Microsoft.UI.Xaml.Controls/RadioButton/RadioButton.cpp"
#undef WINUI_XAML_CHECKBOX_1
    CheckBox::Visual CheckBox::default_content() { return choice_content(*this, false); }
#define WINUI_XAML_CHECKBOX_2
#include "xaml/Microsoft.UI.Xaml.Controls/RadioButton/RadioButton.cpp"
#undef WINUI_XAML_CHECKBOX_2
    void CheckBox::update_state(bool transitions) { choice_state(*this, false, transitions); }
#define WINUI_XAML_CHECKBOX_3
#include "xaml/Microsoft.UI.Xaml.Controls/RadioButton/RadioButton.cpp"
#undef WINUI_XAML_CHECKBOX_3

    CheckBox::Peer CheckBox::OnCreateAutomationPeer()
    {
        return Automation::Peers::CheckBoxAutomationPeer(self().as<Controls::CheckBox>());
    }

#define WINUI_XAML_CHECKBOX_4
#include "xaml/Microsoft.UI.Xaml.Controls/RadioButton/RadioButton.cpp"
#undef WINUI_XAML_CHECKBOX_4

    void CheckBox::OnApplyTemplate()
    {
        Toggle::OnApplyTemplate();
        if (auto glyph = GetTemplateChild(L"CheckGlyph").try_as<Xaml::UIElement>())
            if (glyph.ReadLocalValue(HighContrastAdjustmentProperty()) == Xaml::DependencyProperty::UnsetValue())
                glyph.HighContrastAdjustment(Xaml::ElementHighContrastAdjustment::None);
    }

    void CheckBox::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        auto key = e.Key();
        if (key == Key::Enter) return;
        Toggle::OnKeyDown(e);
        if (!IsThreeState() && enabled() && (key == Key::Add || key == Key::Subtract))
        {
            e.Handled(true);
            pressed(false);
            IsChecked(key == Key::Add);
        }
    }

    static bool affects_state(Toggle::Property const& key, bool hasTemplate)
    {
        return &key == &Toggle::IsCheckedDescriptor || &key == &Toggle::FocusStateDescriptor ||
            (!hasTemplate && (&key == &Toggle::IsEnabledDescriptor || &key == &Toggle::IsPressedDescriptor ||
                &key == &Toggle::IsPointerOverDescriptor || &key == &Toggle::BackgroundDescriptor ||
                &key == &Toggle::BorderBrushDescriptor));
    }

    void CheckBox::replaced(Property const& key, Object const& old, Object const& next)
    {
        Toggle::replaced(key, old, next);
        if (affects_state(key, !!Template())) update_state(true);
        if (&key == &IsCheckedDescriptor && Peer::ListenerExists(Events::PropertyChanged))
        {
            auto state = [](Object const& value) { return box_value(value ? int32_t(unbox_value<bool>(value)) : 2); };
            if (auto current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
                current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(), state(old), state(next));
        }
    }

#define WINUI_XAML_CHECKBOX_5
#include "xaml/Microsoft.UI.Xaml.Controls/RadioButton/RadioButton.cpp"
#undef WINUI_XAML_CHECKBOX_5
}
