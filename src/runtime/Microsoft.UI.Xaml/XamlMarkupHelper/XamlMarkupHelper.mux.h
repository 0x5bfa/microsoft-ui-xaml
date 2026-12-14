// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Markup.XamlMarkupHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    struct XamlMarkupHelper : XamlMarkupHelperT<XamlMarkupHelper>
    {
        static void UnloadObject(Xaml::DependencyObject const& element)
        {
            Xaml::FrameworkElement::DeferTree(element);
        }
    };
}
