// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "Controls.Primitives.DragStartedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct DragStartedEventArgs : DragStartedEventArgsT<DragStartedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        DragStartedEventArgs(double x, double y);
        double HorizontalOffset() const;
        double VerticalOffset() const;

    private:
        double m_x, m_y;
    };
}
