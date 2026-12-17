// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_FOCUSENGAGEMENT)
    void Control::RemoveFocusEngagement()
    {
        if (IsFocusEngaged()) IsFocusEngaged(false);
    }

    void Control::engagement_changed()
    {
        auto owner = host();
        if (!owner) return;
        auto control = self().as<Controls::Control>();
        if (!IsFocusEngaged())
        {
            if (!std::exchange(engaged, false)) return;
            auto data = make_self<FocusDisengagedEventArgs>();
            data->original.set(control);
            using Args = Controls::FocusDisengagedEventArgs;
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::Control, Args>>(
                L"Microsoft.UI.Xaml.Controls.Control.FocusDisengaged", control, data.as<Args>());
            return;
        }
        auto focused = owner->focused.get();
        auto current = focused;
        while (current && current != control) current = node(current).visual_parent();
        if (!current || !IsFocusEngagementEnabled())
        {
            IsFocusEngaged(false);
            throw hresult_illegal_method_call();
        }
        engaged = true;
        auto data = make_self<FocusEngagedEventArgs>();
        data->original.set(control);
        using Args = Controls::FocusEngagedEventArgs;
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::Control, Args>>(
            L"Microsoft.UI.Xaml.Controls.Control.FocusEngaged", control, data.as<Args>());
        if (data->Handled() || !IsFocusEngaged() || !host() || host()->focused.get() != control) return;
        for (auto const& child : children())
        {
            auto target = Input::FocusManager::FindFirstFocusableElement(child).try_as<Xaml::UIElement>();
            if (target && target.Focus(Xaml::FocusState::Keyboard)) break;
        }
    }
#elif defined(WINUI_XAML_INPUTVALIDATION)
    void Control::apply_validation()
    {
        auto input = self().try_as<Controls::IInputValidationControl>();
        if (!input || !input.try_as<Controls::IInputValidationControl2>()) return;
        validation::settings_changed(*this);
        validation::present(*this);
    }
#elif defined(WINUI_XAML_INTERACTION_1)
    Object Control::initial(Property const& key)
    {
        if (&key == &IsEnabledDescriptor || &key == &IsTabStopDescriptor) return box_value(true);
        return FrameworkElement::initial(key);
    }

    void Control::template_child(Visual const& value)
    {
        auto old = visual.get();
        if (old == value) return;
        if (value) validate_child(value);
        visual.set(value);
        if (old) orphan(old);
        if (value)
        {
            if (auto fe = value.try_as<Element>(); fe && Template())
                get_self<FrameworkElement>(fe)->scopeRoot = true;
            adopt(value);
        }
    }

    bool Control::GoToElementStateCore(hstring const& name, bool transitions)
    {
        auto child = visual.get().try_as<Xaml::FrameworkElement>();
        return child && Xaml::implementation::VisualStateManager::change(
            self().as<Controls::Control>(), child, name, transitions);
    }
#elif defined(WINUI_XAML_INTERACTION_2)
    void Control::template_binding(Element const& target, Identifier const& dp, Identifier const& source)
    {
        auto apply = [weak = make_weak(target), dp](Xaml::DependencyObject const& owner, Identifier const& key)
        {
            if (auto child = weak.get())
                get_self<FrameworkElement>(child)->update(descriptor(dp), Source::Template, owner.GetValue(key));
        };
        ControlTemplate::bind(self().as<Controls::Control>(), source, apply);
    }

    void Control::clear_template_bindings()
    {
        for (auto const& [property, token] : templateTokens) UnregisterPropertyChangedCallback(property, token);
        templateTokens.clear();
    }

    bool Control::ApplyTemplate()
    {
        FrameworkElement::prepare();
        if (applied) return false;
        auto blueprint = Template();
        auto build = blueprint ? get_self<ControlTemplate>(blueprint)->build : nullptr;
        applied = true;
        try
        {
            auto value = build ? build(self().as<Controls::Control>()) : default_content();
            template_child(value);
            overridable().OnApplyTemplate();
            update_state(false);
            apply_validation();
            return !!value;
        }
        catch (...)
        {
            clear_template_bindings();
            template_child(nullptr);
            applied = false;
            throw;
        }
    }

    Xaml::DependencyObject Control::GetTemplateChild(hstring const& name)
    {
        auto fe = visual.get().try_as<Xaml::FrameworkElement>();
        return fe ? fe.FindName(name).try_as<Xaml::DependencyObject>() : nullptr;
    }

    void Control::replaced(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replaced(key, old, next);
        if (&key == &DefaultStyleKeyDescriptor || &key == &DefaultStyleResourceUriDescriptor) pendingStyle = true;
        if (&key == &IsFocusEngagedDescriptor) engagement_changed();
        if (&key == &IsFocusEngagementEnabledDescriptor && !IsFocusEngagementEnabled()) RemoveFocusEngagement();
        if (&key == &TemplateDescriptor)
        {
            clear_template_bindings();
            template_child(nullptr);
            applied = false;
        }
        if (&key == &IsEnabledDescriptor)
        {
            if (!IsEnabled() && host()) host()->leaving(self());
            if (auto current = peer.get())
                current.RaisePropertyChangedEvent(Automation::AutomationElementIdentifiers::IsEnabledProperty(), old, next);
            queue_event<Xaml::DependencyPropertyChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.Control.IsEnabledChanged",
                self(), make<Xaml::implementation::DependencyPropertyChangedEventArgs>(IsEnabledProperty(), old, next));
        }
    }
#elif defined(WINUI_XAML_LAYOUTCONTROLS_1)
    Xaml::Thickness Control::inset() { return Template() ? Xaml::Thickness{} : add(Padding(), BorderThickness()); }
#elif defined(WINUI_XAML_LAYOUTCONTROLS_2)
    void Control::paint(Surface& dst, Rect const& r, double alpha)
    {
        if (!Template()) dst.box(r, Background(), BorderBrush(), BorderThickness(), alpha, CornerRadius(), BackgroundSizing());
    }
#else
#include "Controls.Control.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void Control::prepare()
    {
            FrameworkElement::prepare();
            if (Visibility() == Xaml::Visibility::Visible) ApplyTemplate();
        }

    void Control::update_state(bool) {}

    Control::Visual Control::default_content() { return nullptr; }

    Control::Visuals Control::children() { return visual.get() ? Visuals{ visual.get() } : Visuals{}; }

    bool Control::DefaultIsEnabled() { return true; }

    bool Control::enabled() { return IsEnabled(); }
}
#endif
