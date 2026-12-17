// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.StyleSelector.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Xaml::Style StyleSelector::SelectStyle(IInspectable const& item, Xaml::DependencyObject const& container)
    {
            return get_strong().as<Controls::IStyleSelectorOverrides>().SelectStyleCore(item, container);
        }

    Xaml::Style StyleSelector::SelectStyleCore(IInspectable const&, Xaml::DependencyObject const&) { return nullptr; }
}
