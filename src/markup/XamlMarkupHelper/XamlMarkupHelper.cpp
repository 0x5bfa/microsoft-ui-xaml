// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Markup.XamlMarkupHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    void XamlMarkupHelper::UnloadObject(Xaml::DependencyObject const& element)
    {
            Xaml::FrameworkElement::DeferTree(element);
        }
}
