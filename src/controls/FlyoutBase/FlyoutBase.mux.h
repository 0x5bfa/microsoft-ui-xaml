// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.FlyoutBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct FlyoutBase : generated::FlyoutBaseT<FlyoutBase>
    {
        Xaml::XamlRoot XamlRoot() { return root.get(); }
        void XamlRoot(Xaml::XamlRoot const& value) { root = value; }
        void ShowAt(Xaml::FrameworkElement const&);
        void ShowAt(Xaml::DependencyObject const& target, Primitives::FlyoutShowOptions const&)
        {
            ShowAt(target.as<Xaml::FrameworkElement>());
        }
        void Hide();
        weak_ref<Xaml::XamlRoot> root;
    };
}
