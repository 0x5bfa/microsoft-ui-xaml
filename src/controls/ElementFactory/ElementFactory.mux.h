// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ElementFactory.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ElementFactory : generated::ElementFactoryT<ElementFactory>
    {
        Xaml::UIElement GetElement(Xaml::ElementFactoryGetArgs const& args)
        {
            if (!args) throw hresult_invalid_argument();
            return overridable().GetElementCore(args);
        }
        void RecycleElement(Xaml::ElementFactoryRecycleArgs const& args)
        {
            if (!args) throw hresult_invalid_argument();
            overridable().RecycleElementCore(args);
        }
        virtual Xaml::UIElement GetElementCore(Xaml::ElementFactoryGetArgs const& args)
        {
            return args.Data().try_as<Xaml::UIElement>();
        }
        virtual void RecycleElementCore(Xaml::ElementFactoryRecycleArgs const&) {}
    };
}
