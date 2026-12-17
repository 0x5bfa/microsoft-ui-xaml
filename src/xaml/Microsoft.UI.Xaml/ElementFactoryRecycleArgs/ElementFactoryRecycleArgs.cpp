// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "ElementFactoryRecycleArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Xaml::UIElement ElementFactoryRecycleArgs::Element() { return element.get(); }

    void ElementFactoryRecycleArgs::Element(Xaml::UIElement const& value) { element.set(value); }

    Xaml::UIElement ElementFactoryRecycleArgs::Parent() { return parent.get(); }

    void ElementFactoryRecycleArgs::Parent(Xaml::UIElement const& value) { parent.set(value); }
}
