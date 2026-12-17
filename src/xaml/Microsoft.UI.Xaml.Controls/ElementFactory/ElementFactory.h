// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ElementFactory.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ElementFactory : generated::ElementFactoryT<ElementFactory>
    {
        Xaml::UIElement GetElement(Xaml::ElementFactoryGetArgs const& args);
        void RecycleElement(Xaml::ElementFactoryRecycleArgs const& args);
        virtual Xaml::UIElement GetElementCore(Xaml::ElementFactoryGetArgs const& args);
        virtual void RecycleElementCore(Xaml::ElementFactoryRecycleArgs const&);
    };
}
