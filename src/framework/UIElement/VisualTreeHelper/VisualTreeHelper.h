// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.VisualTreeHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct VisualTreeHelper : VisualTreeHelperT<VisualTreeHelper>
    {
        using Point = winrt::Windows::Foundation::Point;
        using Rect = winrt::Windows::Foundation::Rect;
        using Elements = winrt::Windows::Foundation::Collections::IIterable<Xaml::UIElement>;
        using Popups = winrt::Windows::Foundation::Collections::IVectorView<Controls::Primitives::Popup>;
        static Elements FindElementsInHostCoordinates(Point const&, Xaml::UIElement const&, bool = false);
        static Elements FindElementsInHostCoordinates(Rect const&, Xaml::UIElement const&, bool = false);
        static Xaml::DependencyObject GetChild(Xaml::DependencyObject const&, int32_t);
        static int32_t GetChildrenCount(Xaml::DependencyObject const&);
        static Xaml::DependencyObject GetParent(Xaml::DependencyObject const&);
        static void DisconnectChildrenRecursive(Xaml::UIElement const&);
        static Popups GetOpenPopups(Xaml::Window const&);
        static Popups GetOpenPopupsForXamlRoot(Xaml::XamlRoot const&);
    };
}
