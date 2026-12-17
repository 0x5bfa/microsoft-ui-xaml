// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.BindingOperations.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    void BindingOperations::SetBinding(Xaml::DependencyObject const& target, Xaml::DependencyProperty const& dp,
            Data::BindingBase const& binding)
    {
            if (!target) throw hresult_invalid_argument();
            if (auto element = target.try_as<Xaml::FrameworkElement>()) element.SetBinding(dp, binding);
            else get_self<Xaml::implementation::DependencyObject>(target)->bind(dp, binding);
        }
}
