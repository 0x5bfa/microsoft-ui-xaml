// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DataTemplate.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DataTemplate : generated::DataTemplateT<DataTemplate>
    {
        DataTemplate() = default;
#ifdef MUX_PRERELEASE
        explicit DataTemplate(Xaml::DataTemplateElementFactory const& factory)
        {
            if (!factory) throw hresult_invalid_argument();
            callback.set(factory);
        }
        mux::runtime::tracker_ref<Xaml::DataTemplateElementFactory> callback{ tracking };
#endif
        std::function<Xaml::UIElement()> build;
        Xaml::DependencyObject LoadContent();
        Xaml::UIElement GetElement(Xaml::ElementFactoryGetArgs const&);
        void RecycleElement(Xaml::ElementFactoryRecycleArgs const&);
        static void recycle(Xaml::ElementFactoryRecycleArgs const&);
    };
}
