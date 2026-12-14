// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CheckBox/CheckBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RadioButton/RadioButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/CheckBoxAutomationPeer/CheckBoxAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/RadioButtonAutomationPeer/RadioButtonAutomationPeer.mux.h"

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
    RadioButton::RadioButton() { choice_defaults(*this); }
    CheckBox::Visual CheckBox::default_content() { return choice_content(*this, false); }
    RadioButton::Visual RadioButton::default_content() { return choice_content(*this, true); }
    void CheckBox::update_state(bool transitions) { choice_state(*this, false, transitions); }
    void RadioButton::update_state(bool transitions) { choice_state(*this, true, transitions); }

    CheckBox::Peer CheckBox::OnCreateAutomationPeer()
    {
        return Automation::Peers::CheckBoxAutomationPeer(self().as<Controls::CheckBox>());
    }

    RadioButton::Peer RadioButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::RadioButtonAutomationPeer(self().as<Controls::RadioButton>());
    }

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

    void RadioButton::invoke()
    {
        if (!enabled()) return;
        overridable().OnToggle();
        ButtonBase::invoke();
    }

    std::vector<Controls::RadioButton> RadioButton::members()
    {
        auto scope = visual_parent();
        auto name = GroupName();
        if (!name.empty() && scope)
            while (auto parent = node(scope).visual_parent()) scope = parent;

        // Snapshot the group before Unchecked handlers are allowed to modify the visual tree.
        std::vector<Controls::RadioButton> result;
        auto collect = [&](auto&& visit, Visual const& parent) -> void
        {
            auto children = node(parent).children();
            std::stable_sort(children.begin(), children.end(), [](auto const& left, auto const& right)
            {
                return left.TabIndex() < right.TabIndex();
            });
            for (auto const& child : children)
            {
                if (auto radio = child.try_as<Controls::RadioButton>(); radio && radio.GroupName() == name)
                    result.push_back(radio);
                if (!name.empty()) visit(visit, child);
            }
        };
        if (scope) collect(collect, scope);
        return result;
    }

    void RadioButton::update_group()
    {
        if (auto value = IsChecked(); value && !value.Value()) return;
        auto me = self();
        for (auto const& other : members())
        {
            if (other == me || other.GroupName() != GroupName()) continue;
            if (auto value = IsChecked(); value && !value.Value()) return;
            if (auto value = other.IsChecked(); !value || value.Value()) other.IsChecked(false);
        }
    }

    void RadioButton::context_changed()
    {
        Toggle::context_changed();
        update_group();
    }

    void RadioButton::changing_root(bool live)
    {
        Toggle::changing_root(live);
        if (live) update_group();
    }

    void RadioButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &IsCheckedDescriptor && unbox_value_or<bool>(next, false)) update_group();
        Toggle::replaced(key, old, next);
        if (&key == &GroupNameDescriptor) update_group();
        if (affects_state(key, !!Template())) update_state(true);
        if (&key != &IsCheckedDescriptor) return;
        bool before = unbox_value_or<bool>(old, false), after = unbox_value_or<bool>(next, false);
        if (before == after) return;
        auto eventId = after ? Events::SelectionItemPatternOnElementSelected : Events::SelectionItemPatternOnElementRemovedFromSelection;
        if (Peer::ListenerExists(eventId) || Peer::ListenerExists(Events::PropertyChanged))
            if (auto current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
            {
                current.RaisePropertyChangedEvent(Automation::SelectionItemPatternIdentifiers::IsSelectedProperty(),
                    box_value(before), box_value(after));
                current.RaiseAutomationEvent(eventId);
            }
    }

    void RadioButton::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        if (e.Key() == Key::Enter) return;
        Toggle::OnKeyDown(e);
        auto key = e.OriginalKey();
        bool forward = key == Key::Right || key == Key::Down;
        if (e.Handled() || (!forward && key != Key::Left && key != Key::Up)) return;
        e.Handled(true);
        auto group = members();
        auto here = std::find(group.begin(), group.end(), self().as<Controls::RadioButton>());
        if (here == group.end()) return;
        auto index = static_cast<size_t>(here - group.begin());
        for (size_t i = 1; i < group.size(); ++i)
        {
            index = (index + (forward ? 1 : group.size() - 1)) % group.size();
            auto const& item = group[index];
            if (item.IsEnabled() && item.IsTabStop() && item.Visibility() == Xaml::Visibility::Visible &&
                item.Focus(Xaml::FocusState::Keyboard)) break;
        }
    }
}
