// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentPresenter/ContentPresenter.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ControlTemplate/ControlTemplate.h"
#include "runtime/Microsoft.UI.Xaml.Controls/UserControl/UserControl.h"
#include "runtime/Microsoft.UI.Xaml/DependencyPropertyChangedEventArgs/DependencyPropertyChangedEventArgs.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using namespace winrt::Windows::Foundation;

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

    void ControlTemplate::bind(Controls::Control const& parent, Identifier const& source,
        Xaml::DependencyPropertyChangedCallback const& apply)
    {
        apply(parent, source);
        auto& tokens = get_self<Control>(parent)->templateTokens;
        auto token = parent.RegisterPropertyChangedCallback(source, apply);
        try { tokens.emplace_back(source, token); }
        catch (...) { parent.UnregisterPropertyChangedCallback(source, token); throw; }
    }

    void ControlTemplate::bind(Controls::Control const& parent, Identifier const& source,
        Xaml::FrameworkElement const& target, Identifier const& dp)
    {
        get_self<Control>(parent)->template_binding(target, dp, source);
    }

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

    void UserControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ContentDescriptor) template_child(Content());
    }

    static Xaml::UIElement content_visual(IInspectable const& value, Xaml::DataTemplate blueprint,
        Controls::DataTemplateSelector const& selector, Xaml::UIElement const& owner)
    {
        if (!blueprint && selector) blueprint = selector.SelectTemplate(value, owner);
        if (blueprint)
        {
            Xaml::ElementFactoryGetArgs args;
            args.Data(value);
            args.Parent(owner);
            return blueprint.as<Xaml::IElementFactory>().GetElement(args);
        }
        if (!value) return nullptr;
        if (auto child = value.try_as<Xaml::UIElement>()) return child;
        Controls::TextBlock text;
        // Plain content is the owner's label, not a separate input target.
        text.IsHitTestVisible(false);
        text.Text(mux::runtime::item_text(value));
        return text;
    }

    Xaml::UIElement ContentControl::default_content()
    {
        return content_visual(Content(), ContentTemplate(), ContentTemplateSelector(), self());
    }

    void ContentPresenter::refresh_content()
    {
        auto next = content_visual(Content(), ContentTemplate(), ContentTemplateSelector(), self());
        auto old = presented.get();
        if (old == next) return;
        if (next) validate_child(next);
        presented.set(next);
        if (old) orphan(old);
        if (next) adopt(next);
        InvalidateMeasure();
    }

    void ContentControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (applied && !Template() && (&key == &ContentDescriptor ||
            &key == &ContentTemplateDescriptor || &key == &ContentTemplateSelectorDescriptor))
            template_child(default_content());
        if (&key == &ContentDescriptor) overridable().OnContentChanged(old, next);
        if (&key == &ContentTemplateDescriptor)
            overridable().OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
        if (&key == &ContentTemplateSelectorDescriptor)
            overridable().OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(), next.try_as<Controls::DataTemplateSelector>());
    }
}
