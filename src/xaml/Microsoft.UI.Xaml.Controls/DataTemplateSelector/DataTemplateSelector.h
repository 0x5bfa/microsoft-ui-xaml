// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DataTemplateSelector.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DataTemplateSelector : mux::runtime::Tracked<DataTemplateSelector, DataTemplateSelectorT<DataTemplateSelector, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        Xaml::DataTemplate SelectTemplate(IInspectable const& item, Xaml::DependencyObject const& container);
        Xaml::DataTemplate SelectTemplate(IInspectable const& item);
        virtual Xaml::DataTemplate SelectTemplateCore(IInspectable const& item, Xaml::DependencyObject const&);
        virtual Xaml::DataTemplate SelectTemplateCore(IInspectable const&);
        Xaml::UIElement GetElement(Xaml::ElementFactoryGetArgs const& args);
        void RecycleElement(Xaml::ElementFactoryRecycleArgs const& args);
    };
}
