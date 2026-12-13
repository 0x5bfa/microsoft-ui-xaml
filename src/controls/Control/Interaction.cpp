// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.types.g.h"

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

    void Control::template_binding(Element const& target, Identifier const& dp, Identifier const& source)
    {
        auto apply = [weak = make_weak(target), dp](Xaml::DependencyObject const& owner, Identifier const& key)
        {
            if (auto child = weak.get())
                get_self<FrameworkElement>(child)->update(descriptor(dp), Source::Template, owner.GetValue(key));
        };
        apply(element(), source);
        templateTokens.emplace_back(source, RegisterPropertyChangedCallback(source, apply));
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
            raise<Xaml::DependencyPropertyChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.Control.IsEnabledChanged",
                self(), make<Xaml::implementation::DependencyPropertyChangedEventArgs>(IsEnabledProperty(), old, next));
        }
    }

    void UserControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ContentDescriptor) template_child(Content());
    }

    void ContentControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ContentDescriptor)
        {
            if (applied && !Template()) template_child(default_content());
            overridable().OnContentChanged(old, next);
        }
        if (&key == &ContentTemplateDescriptor)
            overridable().OnContentTemplateChanged(old.try_as<DataTemplate>(), next.try_as<DataTemplate>());
        if (&key == &ContentTemplateSelectorDescriptor)
            overridable().OnContentTemplateSelectorChanged(old.try_as<DataTemplateSelector>(), next.try_as<DataTemplateSelector>());
    }

    void Control::on_key(Input::KeyRoutedEventArgs const& e, bool down, bool preview)
    {
        if (preview)
        {
            if (down) overridable().OnPreviewKeyDown(e);
            else overridable().OnPreviewKeyUp(e);
        }
        else if (down) overridable().OnKeyDown(e);
        else overridable().OnKeyUp(e);
    }

    void Control::on_focus(Xaml::RoutedEventArgs const& e, bool got)
    {
        if (got) overridable().OnGotFocus(e);
        else overridable().OnLostFocus(e);
    }

    void Control::on_pointer(Input::PointerRoutedEventArgs const& e, PointerAction action)
    {
        switch (action)
        {
        case PointerAction::Enter: overridable().OnPointerEntered(e); break;
        case PointerAction::Exit: overridable().OnPointerExited(e); break;
        case PointerAction::Down: overridable().OnPointerPressed(e); break;
        case PointerAction::Move: overridable().OnPointerMoved(e); break;
        case PointerAction::Up: overridable().OnPointerReleased(e); break;
        case PointerAction::Cancel: overridable().OnPointerCanceled(e); break;
        case PointerAction::Wheel: overridable().OnPointerWheelChanged(e); break;
        case PointerAction::Lost: overridable().OnPointerCaptureLost(e); break;
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;
    using Handler = winrt::Windows::Foundation::EventHandler<Object>;

    void FlyoutBase::ShowAt(Xaml::FrameworkElement const& value)
    {
        if (!value) throw hresult_invalid_argument();
        if (IsOpen()) return;
        root = value.XamlRoot();
        auto sender = get_strong().as<Object>();
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Opening", sender, Object{ nullptr });
        update(IsOpenDescriptor, Source::Inherited, box_value(true));
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Opened", sender, Object{ nullptr });
    }

    void FlyoutBase::Hide()
    {
        if (!IsOpen()) return;
        update(IsOpenDescriptor, Source::Inherited, box_value(false));
        root = {};
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Closed", get_strong().as<Object>(), Object{ nullptr });
    }
}
