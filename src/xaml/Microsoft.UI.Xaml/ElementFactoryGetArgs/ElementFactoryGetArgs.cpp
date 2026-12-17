// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "ElementFactoryGetArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    winrt::Windows::Foundation::IInspectable ElementFactoryGetArgs::Data() { return data.get(); }

    void ElementFactoryGetArgs::Data(IInspectable const& value) { data.set(value); }

    Xaml::UIElement ElementFactoryGetArgs::Parent() { return parent.get(); }

    void ElementFactoryGetArgs::Parent(Xaml::UIElement const& value) { parent.set(value); }
}
