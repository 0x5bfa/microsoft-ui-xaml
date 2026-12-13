// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Internal.LayoutTransitionElementUtilities.g.h"

namespace winrt::Microsoft::UI::Xaml::Internal::implementation
{
    struct LayoutTransitionElementUtilities
    {
        static Xaml::UIElement CreateLayoutTransitionElement(Xaml::UIElement const&, Xaml::UIElement const&);
        static void DestroyLayoutTransitionElement(Xaml::UIElement const&, Xaml::UIElement const&, Xaml::UIElement const&);
    };
}
