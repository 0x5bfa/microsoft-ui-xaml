// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COMMANDBARFLYOUT_MEMBERS)
    Xaml::DependencyProperty AutomationBridge::ControlTypeProperty()
    {
        // Static attached property with a change callback. A caller can set
        // it through SetValue or a style, bypassing the projected setter.
        using Kind = winrt::Windows::UI::Xaml::Interop::TypeKind;
        static std::mutex guard;
        static weak_ref<Xaml::DependencyProperty> cached;
        std::scoped_lock lock(guard);
        if (auto property = cached.get()) return property;
        auto metadata = Xaml::PropertyMetadata(box_value(Type::Custom),
            [](Xaml::DependencyObject const& sender, Xaml::DependencyPropertyChangedEventArgs const& args)
            {
                if (auto element = sender.try_as<Xaml::UIElement>())
                    Automation::AutomationProperties::SetAutomationControlType(element, unbox_value<Type>(args.NewValue()));
            });
        auto property = Xaml::DependencyProperty::RegisterAttached(L"ControlType",
            { hstring(name_of<Type>()), Kind::Metadata },
            { L"Microsoft.UI.Xaml.Controls.Primitives.CommandBarFlyoutCommandBarAutomationProperties", Kind::Metadata }, metadata);
        cached = property;
        return property;
    }

    AutomationBridge::Type AutomationBridge::GetControlType(Xaml::UIElement const& element)
    {
        if (!element) throw hresult_invalid_argument();
        return unbox_value<Type>(element.GetValue(ControlTypeProperty()));
    }

    void AutomationBridge::SetControlType(Xaml::UIElement const& element, Type const& value)
    {
        if (!element) throw hresult_invalid_argument();
        element.SetValue(ControlTypeProperty(), box_value(value));
    }
#else
#include "Controls.Primitives.CommandBarFlyoutCommandBarAutomationProperties.factory.g.inl"
#endif
