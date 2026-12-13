// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DataTemplateSelector.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DataTemplateSelector : mux::runtime::Tracked<DataTemplateSelector, DataTemplateSelectorT<DataTemplateSelector, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        Xaml::DataTemplate SelectTemplate(IInspectable const& item, Xaml::DependencyObject const& container)
        {
            return get_strong().as<Controls::IDataTemplateSelectorOverrides>().SelectTemplateCore(item, container);
        }
        Xaml::DataTemplate SelectTemplate(IInspectable const& item)
        {
            return get_strong().as<Controls::IDataTemplateSelectorOverrides>().SelectTemplateCore(item);
        }
        virtual Xaml::DataTemplate SelectTemplateCore(IInspectable const& item, Xaml::DependencyObject const&)
        {
            return SelectTemplate(item);
        }
        virtual Xaml::DataTemplate SelectTemplateCore(IInspectable const&) { return nullptr; }
        Xaml::UIElement GetElement(Xaml::ElementFactoryGetArgs const& args)
        {
            if (!args) throw hresult_invalid_argument();
            auto choice = SelectTemplate(args.Data(), args.Parent());
            return choice ? choice.as<Xaml::IElementFactory>().GetElement(args) : nullptr;
        }
        void RecycleElement(Xaml::ElementFactoryRecycleArgs const& args);
    };
}
