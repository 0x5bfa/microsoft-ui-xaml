// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "Controls.Primitives.ToggleSwitchTemplateSettings.mux.g.h"
#include "controls/ToggleSwitch/ToggleSwitch.mux.h"
#include "runtime/ToggleSwitchAutomationPeer/ToggleSwitchAutomationPeer.mux.h"
#include "runtime/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "controls/ItemsControl/ItemValues.h"

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using SwitchSettings = Primitives::implementation::ToggleSwitchTemplateSettings;
    using Key = mux::runtime::Key;

    static hstring switch_string(UINT id, wchar_t const* fallback)
    {
        // The framework's MUI strings retain the published resource IDs.
        wchar_t* text{};
        auto length = LoadStringW(reinterpret_cast<HMODULE>(&__ImageBase), id, reinterpret_cast<LPWSTR>(&text), 0);
        return length > 0 ? hstring(text, static_cast<uint32_t>(length)) : hstring(fallback);
    }

    ToggleSwitch::ToggleSwitch()
    {
        m_settings.set(make<SwitchSettings>());
        initialize(OnContentDescriptor, box_value(switch_string(5041, L"On")));
        initialize(OffContentDescriptor, box_value(switch_string(5042, L"Off")));
        initialize(HorizontalAlignmentDescriptor, box_value(Xaml::HorizontalAlignment::Left));
        initialize(VerticalAlignmentDescriptor, box_value(Xaml::VerticalAlignment::Center));
        initialize(ManipulationModeDescriptor, box_value(Input::ManipulationModes::System | Input::ManipulationModes::TranslateX));
    }

    ToggleSwitch::Peer ToggleSwitch::OnCreateAutomationPeer()
    {
        return Automation::Peers::ToggleSwitchAutomationPeer(self().as<Controls::ToggleSwitch>());
    }

    ToggleSwitch::Visual ToggleSwitch::default_content()
    {
        Controls::StackPanel rootPanel;
        get_self<Xaml::implementation::FrameworkElement>(rootPanel.as<Element>())->scopeRoot = true;
        rootPanel.Spacing(4);
        Controls::ContentPresenter header;
        header.Name(L"HeaderContentPresenter");
        template_binding(header, Controls::ContentPresenter::ContentTemplateProperty(), HeaderTemplateProperty());
        template_binding(header, Controls::ContentPresenter::ContentProperty(), HeaderProperty());
        rootPanel.Children().Append(header);

        Controls::Grid area;
        area.Name(L"SwitchAreaGrid");
        area.MinHeight(32);
        rootPanel.Children().Append(area);
        Controls::StackPanel line;
        line.Orientation(Controls::Orientation::Horizontal);
        line.Spacing(12);
        line.VerticalAlignment(Xaml::VerticalAlignment::Center);
        area.Children().Append(line);

        Controls::Grid track;
        track.Width(44);
        track.Height(20);
        line.Children().Append(track);
        Controls::Border background;
        background.Name(L"SwitchKnobBounds");
        background.CornerRadius({ 10, 10, 10, 10 });
        background.BorderThickness({ 1, 1, 1, 1 });
        track.Children().Append(background);
        Controls::Grid knob;
        knob.Width(20);
        knob.Height(20);
        knob.Name(L"SwitchKnob");
        knob.HorizontalAlignment(Xaml::HorizontalAlignment::Left);
        knob.RenderTransform(Media::TranslateTransform{});
        Controls::Border dot;
        dot.Name(L"KnobFill");
        dot.CornerRadius({ 6, 6, 6, 6 });
        dot.Width(10);
        dot.Height(10);
        knob.Children().Append(dot);
        track.Children().Append(knob);

        Controls::Grid labels;
        line.Children().Append(labels);
        for (bool on : { true, false })
        {
            Controls::ContentPresenter label;
            label.Name(on ? L"OnContentPresenter" : L"OffContentPresenter");
            label.VerticalAlignment(Xaml::VerticalAlignment::Center);
            template_binding(label, Controls::ContentPresenter::ContentTemplateProperty(),
                on ? OnContentTemplateProperty() : OffContentTemplateProperty());
            template_binding(label, Controls::ContentPresenter::ContentProperty(), on ? OnContentProperty() : OffContentProperty());
            template_binding(label, Controls::ContentPresenter::ForegroundProperty(), ForegroundProperty());
            labels.Children().Append(label);
        }

        Primitives::Thumb thumb;
        thumb.Name(L"SwitchThumb");
        thumb.IsTabStop(false);
        thumb.Background(Media::SolidColorBrush(winrt::Windows::UI::Color{}));
        Automation::AutomationProperties::SetAccessibilityView(thumb, Automation::Peers::AccessibilityView::Raw);
        area.Children().Append(thumb);
        return rootPanel;
    }

    void ToggleSwitch::OnApplyTemplate()
    {
        Control::OnApplyTemplate();
        auto resized = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto control = weak.get()) control->update_geometry();
        };
        m_resized = element().SizeChanged(auto_revoke, resized);
        if (auto knob = GetTemplateChild(L"SwitchKnob").try_as<Element>())
        {
            m_knob.transform = knob.RenderTransform().try_as<Media::TranslateTransform>();
            m_knobResized = knob.SizeChanged(auto_revoke, resized);
        }
        if (auto curtain = GetTemplateChild(L"SwitchCurtain").try_as<Element>())
            m_curtain.transform = curtain.RenderTransform().try_as<Media::TranslateTransform>();
        if (auto boundsPart = GetTemplateChild(L"SwitchKnobBounds").try_as<Element>())
            m_boundsResized = boundsPart.SizeChanged(auto_revoke, resized);
        if (auto thumb = GetTemplateChild(L"SwitchThumb").try_as<Primitives::Thumb>())
        {
            m_tapped = thumb.Tapped(auto_revoke, [weak = get_weak()](auto const&, Input::TappedRoutedEventArgs const& e)
            {
                if (auto control = weak.get(); control && control->enabled() && !e.Handled() && !control->m_dragging)
                {
                    // The host can also raise Tapped for a drag that ends over the same thumb.
                    if (!std::exchange(control->m_moved, false)) control->invoke();
                    e.Handled(true);
                }
            });
            m_started = thumb.DragStarted(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto control = weak.get(); control && control->enabled())
                {
                    control->m_dragging = true;
                    control->m_moved = false;
                    control->Focus(Xaml::FocusState::Pointer);
                    for (auto part : { &control->m_knob, &control->m_curtain })
                        if (auto transform = part->transform.get()) part->translation = transform.X();
                    control->update_state(true);
                    control->translate();
                }
            });
            m_delta = thumb.DragDelta(auto_revoke, [weak = get_weak()](auto const&, Primitives::DragDeltaEventArgs const& e)
            {
                if (auto control = weak.get(); control && control->m_dragging && e.HorizontalChange() != 0)
                {
                    control->m_moved = true;
                    auto delta = e.HorizontalChange() * (control->FlowDirection() == Xaml::FlowDirection::RightToLeft ? -1. : 1.);
                    control->m_knob.translation += delta;
                    control->m_curtain.translation += delta;
                    control->translate();
                }
            });
            m_completed = thumb.DragCompleted(auto_revoke, [weak = get_weak()](auto const&, Primitives::DragCompletedEventArgs const& e)
            {
                if (auto control = weak.get()) control->complete(e.Canceled());
            });
        }
        update_geometry();
    }

    void ToggleSwitch::update_geometry()
    {
        auto knob = GetTemplateChild(L"SwitchKnob").try_as<Element>();
        auto boundsPart = GetTemplateChild(L"SwitchKnobBounds").try_as<Element>();
        if (auto transform = m_knob.transform.get(); transform && knob && boundsPart)
        {
            auto margin = knob.Margin();
            auto distance = std::max(0., boundsPart.ActualWidth() - knob.ActualWidth() -
                std::min(0., margin.Left) - std::min(0., margin.Right));
            if (!m_dragging)
                m_knob.minimum = Template() ? transform.X() - (IsOn() ? distance : 0.) : 0.;
            m_knob.maximum = m_knob.minimum + distance;
            if (!Template() && !m_dragging) transform.X(IsOn() ? distance : 0.);
        }
        if (auto curtain = GetTemplateChild(L"SwitchCurtainBounds").try_as<Element>())
        {
            auto width = curtain.ActualWidth();
            if (auto clip = GetTemplateChild(L"SwitchCurtainClip").try_as<Element>())
            {
                Media::RectangleGeometry rectangle;
                rectangle.Rect({ 0, 0, static_cast<float>(width), static_cast<float>(curtain.ActualHeight()) });
                clip.Clip(rectangle);
            }
            if (auto transform = m_curtain.transform.get(); transform && !m_dragging)
                m_curtain.minimum = transform.X() - (IsOn() ? width : 0.);
            m_curtain.maximum = m_curtain.minimum + width;
        }
        auto settings = get_self<SwitchSettings>(TemplateSettings());
        settings->update(SwitchSettings::KnobOffToOnOffsetDescriptor, Source::Inherited, box_value(m_knob.minimum - m_knob.maximum));
        settings->update(SwitchSettings::KnobOnToOffOffsetDescriptor, Source::Inherited, box_value(m_knob.maximum - m_knob.minimum));
        settings->update(SwitchSettings::CurtainOffToOnOffsetDescriptor, Source::Inherited, box_value(m_curtain.minimum - m_curtain.maximum));
        settings->update(SwitchSettings::CurtainOnToOffOffsetDescriptor, Source::Inherited, box_value(m_curtain.maximum - m_curtain.minimum));
    }

    void ToggleSwitch::translate()
    {
        auto settings = get_self<SwitchSettings>(TemplateSettings());
        auto move = [&](Part& part, Property const& off, Property const& on)
        {
            if (auto transform = part.transform.get())
            {
                double translation = std::clamp(part.translation, part.minimum, part.maximum);
                transform.X(translation);
                settings->update(off, Source::Inherited, box_value(translation - part.minimum));
                settings->update(on, Source::Inherited, box_value(translation - part.maximum));
            }
        };
        move(m_knob, SwitchSettings::KnobCurrentToOffOffsetDescriptor, SwitchSettings::KnobCurrentToOnOffsetDescriptor);
        move(m_curtain, SwitchSettings::CurtainCurrentToOffOffsetDescriptor, SwitchSettings::CurtainCurrentToOnOffsetDescriptor);
    }

    void ToggleSwitch::complete(bool canceled)
    {
        if (!std::exchange(m_dragging, false)) return;
        double halfway = (m_knob.minimum + m_knob.maximum) / 2;
        bool crossed = IsOn() ? m_knob.translation <= halfway : m_knob.translation >= halfway;
        for (auto part : { &m_knob, &m_curtain })
            if (auto transform = part->transform.get()) transform.ClearValue(Media::TranslateTransform::XProperty());
        if (!canceled && m_moved && crossed) invoke();
        else update_state(true);
    }

    void ToggleSwitch::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        if (!enabled() || m_dragging || e.Handled()) return;
        m_keyDown = e.OriginalKey() == Key::Space || e.OriginalKey() == Key::GamepadA;
        if (m_keyDown) e.Handled(true);
    }

    void ToggleSwitch::OnKeyUp(Input::KeyRoutedEventArgs const& e)
    {
        auto key = e.OriginalKey();
        if (key != Key::Space && key != Key::GamepadA) return;
        auto down = std::exchange(m_keyDown, false);
        if (enabled() && !m_dragging && !e.Handled() && (down || key == Key::GamepadA))
        {
            invoke();
            e.Handled(true);
        }
    }

    void ToggleSwitch::OnPointerEntered(Input::PointerRoutedEventArgs const&) { m_over = enabled(); update_state(true); }
    void ToggleSwitch::OnPointerExited(Input::PointerRoutedEventArgs const&) { m_over = false; update_state(true); }

    void ToggleSwitch::invoke()
    {
        if (!enabled()) return;
        IsOn(!IsOn());
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Invoke, self());
    }

    void ToggleSwitch::OnToggled()
    {
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.ToggleSwitch.Toggled", self(), args.as<Xaml::RoutedEventArgs>());
        if (!m_dragging) update_state(true);
    }

    void ToggleSwitch::OnHeaderChanged(Object const&, Object const&) { update_presenters(); }
    void ToggleSwitch::OnOnContentChanged(Object const&, Object const&) { update_presenters(); }
    void ToggleSwitch::OnOffContentChanged(Object const&, Object const&) { update_presenters(); }

    void ToggleSwitch::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            m_tapped.revoke();
            m_started.revoke();
            m_delta.revoke();
            m_completed.revoke();
            m_resized.revoke();
            m_knobResized.revoke();
            m_boundsResized.revoke();
            m_knob = {};
            m_curtain = {};
            m_dragging = m_moved = false;
        }
        Control::replaced(key, old, next);
        if (&key == &IsOnDescriptor)
        {
            OnToggled();
            if (Peer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
                if (auto current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
                    current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(),
                        box_value(int32_t(unbox_value<bool>(old))), box_value(int32_t(unbox_value<bool>(next))));
        }
        else if (&key == &HeaderDescriptor) OnHeaderChanged(old, next);
        else if (&key == &OnContentDescriptor) OnOnContentChanged(old, next);
        else if (&key == &OffContentDescriptor) OnOffContentChanged(old, next);
        else if (&key == &HeaderTemplateDescriptor) update_presenters();
        else if (&key == &IsEnabledDescriptor || &key == &VisibilityDescriptor || &key == &FocusStateDescriptor
#ifdef MUX_PRERELEASE
            || &key == &HeaderPlacementDescriptor
#endif
            )
        {
            if (FocusState() == Xaml::FocusState::Unfocused) m_keyDown = false;
            if (!enabled() || Visibility() != Xaml::Visibility::Visible)
            {
                m_over = m_keyDown = false;
                complete(true);
            }
            update_state(true);
        }
    }

    void ToggleSwitch::update_presenters()
    {
        if (!applied) return;
        if (auto header = GetTemplateChild(L"HeaderContentPresenter").try_as<Element>())
            header.Visibility(Header() || HeaderTemplate() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        if (!Template())
            for (bool on : { true, false })
                if (auto label = GetTemplateChild(on ? L"OnContentPresenter" : L"OffContentPresenter").try_as<Element>())
                    label.Visibility(on == IsOn() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
    }

    void ToggleSwitch::update_state(bool transitions)
    {
        if (!applied) return;
        auto state = [&](wchar_t const* name) { VisualStateManager::GoToState(self().as<Controls::Control>(), name, transitions); };
        state(!enabled() ? L"Disabled" : m_dragging ? L"Pressed" : m_over ? L"PointerOver" : L"Normal");
        state(!enabled() || FocusState() == Xaml::FocusState::Unfocused ? L"Unfocused" :
            FocusState() == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused");
        if (m_dragging) state(L"Dragging");
        else
        {
            state(IsOn() ? L"On" : L"Off");
            state(IsOn() ? L"OnContent" : L"OffContent");
        }
#ifdef MUX_PRERELEASE
        bool left = HeaderPlacement() == Controls::ControlHeaderPlacement::Left;
        state(left ? L"LeftHeader" : L"TopHeader");
        if (!Template())
            if (auto panel = visual.get().try_as<Controls::StackPanel>())
                panel.Orientation(left ? Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
#endif
        update_presenters();
        if (auto thumb = GetTemplateChild(L"SwitchThumb").try_as<Primitives::Thumb>()) thumb.IsEnabled(enabled());
        if (Template()) return;
        using Color = winrt::Windows::UI::Color;
        auto brush = Media::SolidColorBrush(IsOn() ? Color{ 255, 0, 103, 192 } : Color{ 255, 115, 115, 115 });
        if (auto frame = GetTemplateChild(L"SwitchKnobBounds").try_as<Controls::Border>())
        {
            frame.Background(IsOn() ? brush : nullptr);
            frame.BorderBrush(brush);
            frame.Opacity(!enabled() ? .4 : m_dragging ? .7 : m_over ? .87 : 1.);
        }
        if (auto fill = GetTemplateChild(L"KnobFill").try_as<Controls::Border>())
            fill.Background(IsOn() ? Media::SolidColorBrush(Color{ 255, 255, 255, 255 }) : brush);
        if (!m_dragging)
            if (auto transform = m_knob.transform.get()) transform.X(IsOn() ? m_knob.maximum : m_knob.minimum);
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring ToggleSwitchAutomationPeer::GetLocalizedControlTypeCore()
    {
        return Controls::implementation::switch_string(5240, L"toggle switch");
    }

    hstring ToggleSwitchAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        auto control = Owner().try_as<Controls::ToggleSwitch>();
        if (!name.empty() || !control) return name;
        auto header = mux::runtime::item_text(control.Header());
        auto content = control.IsOn() ? Controls::ToggleSwitch::OnContentProperty() : Controls::ToggleSwitch::OffContentProperty();
        if (control.ReadLocalValue(content) == Xaml::DependencyProperty::UnsetValue()) return header;
        auto text = mux::runtime::item_text(control.GetValue(content));
        return header.empty() ? text : text.empty() ? header : header + L" " + text;
    }

    ToggleSwitchAutomationPeer::Point ToggleSwitchAutomationPeer::GetClickablePointCore()
    {
        if (auto control = Owner().try_as<Controls::ToggleSwitch>())
        {
            auto thumb = get_self<Controls::implementation::ToggleSwitch>(control)->GetTemplateChild(L"SwitchThumb").try_as<Xaml::UIElement>();
            if (thumb)
                if (auto current = Peers::FrameworkElementAutomationPeer::CreatePeerForElement(thumb)) return current.GetClickablePoint();
        }
        return FrameworkElementAutomationPeer::GetClickablePointCore();
    }

    Automation::ToggleState ToggleSwitchAutomationPeer::ToggleState()
    {
        return Owner().as<Controls::ToggleSwitch>().IsOn() ? Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    void ToggleSwitchAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Xaml::implementation::UIElement::node(Owner()).invoke();
    }
}
