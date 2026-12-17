// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DATATEMPLATE)
    void DataTemplateSelector::RecycleElement(Xaml::ElementFactoryRecycleArgs const& args)
    {
        Xaml::implementation::DataTemplate::recycle(args);
    }
#else
#include "Controls.DataTemplateSelector.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Xaml::DataTemplate DataTemplateSelector::SelectTemplate(IInspectable const& item, Xaml::DependencyObject const& container)
    {
            return get_strong().as<Controls::IDataTemplateSelectorOverrides>().SelectTemplateCore(item, container);
        }

    Xaml::DataTemplate DataTemplateSelector::SelectTemplate(IInspectable const& item)
    {
            return get_strong().as<Controls::IDataTemplateSelectorOverrides>().SelectTemplateCore(item);
        }

    Xaml::DataTemplate DataTemplateSelector::SelectTemplateCore(IInspectable const& item, Xaml::DependencyObject const&)
    {
            return SelectTemplate(item);
        }

    Xaml::DataTemplate DataTemplateSelector::SelectTemplateCore(IInspectable const&) { return nullptr; }

    Xaml::UIElement DataTemplateSelector::GetElement(Xaml::ElementFactoryGetArgs const& args)
    {
            if (!args) throw hresult_invalid_argument();
            auto choice = SelectTemplate(args.Data(), args.Parent());
            return choice ? choice.as<Xaml::IElementFactory>().GetElement(args) : nullptr;
        }
}
#endif
