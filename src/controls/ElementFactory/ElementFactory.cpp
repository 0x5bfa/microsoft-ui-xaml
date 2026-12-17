// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ElementFactory.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Xaml::UIElement ElementFactory::GetElement(Xaml::ElementFactoryGetArgs const& args)
    {
            if (!args) throw hresult_invalid_argument();
            return overridable().GetElementCore(args);
        }

    void ElementFactory::RecycleElement(Xaml::ElementFactoryRecycleArgs const& args)
    {
            if (!args) throw hresult_invalid_argument();
            overridable().RecycleElementCore(args);
        }

    Xaml::UIElement ElementFactory::GetElementCore(Xaml::ElementFactoryGetArgs const& args)
    {
            return args.Data().try_as<Xaml::UIElement>();
        }

    void ElementFactory::RecycleElementCore(Xaml::ElementFactoryRecycleArgs const&) {}
}
