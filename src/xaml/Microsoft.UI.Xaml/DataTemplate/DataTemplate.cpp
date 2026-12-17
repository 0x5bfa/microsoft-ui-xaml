// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DataTemplateSelector/DataTemplateSelector.h"
#include "xaml/Microsoft.UI.Xaml/DataTemplate/DataTemplate.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Xaml::DependencyObject DataTemplate::LoadContent()
    {
        tracking.check_thread();
        Xaml::UIElement root{ nullptr };
        if (auto factory = callback.get()) root = factory();
        else if (build) root = build();
        if (auto element = root.try_as<Xaml::FrameworkElement>()) get_self<FrameworkElement>(element)->scopeRoot = true;
        return root;
    }

    Xaml::UIElement DataTemplate::GetElement(Xaml::ElementFactoryGetArgs const& args)
    {
        if (!args) throw hresult_invalid_argument();
        auto root = LoadContent().try_as<Xaml::UIElement>();
        if (auto element = root.try_as<Xaml::FrameworkElement>()) element.DataContext(args.Data());
        return root;
    }

    void DataTemplate::recycle(Xaml::ElementFactoryRecycleArgs const& args)
    {
        if (!args) throw hresult_invalid_argument();
        if (auto element = args.Element().try_as<Xaml::FrameworkElement>())
        {
            if (auto extension = GetExtensionInstance(element)) extension.ResetTemplate();
            element.ClearValue(Xaml::FrameworkElement::DataContextProperty());
        }
    }

    void DataTemplate::RecycleElement(Xaml::ElementFactoryRecycleArgs const& args) { recycle(args); }

    DataTemplate::DataTemplate(Xaml::DataTemplateElementFactory const& factory)
    {
        if (!factory) throw hresult_invalid_argument();
        callback.set(factory);
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_DATATEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls/DataTemplateSelector/DataTemplateSelector.cpp"
#undef WINUI_XAML_DATATEMPLATE
}
