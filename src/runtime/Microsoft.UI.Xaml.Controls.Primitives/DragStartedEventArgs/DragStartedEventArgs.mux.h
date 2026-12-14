// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "Controls.Primitives.DragStartedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct DragStartedEventArgs : DragStartedEventArgsT<DragStartedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        DragStartedEventArgs(double x, double y) :
            m_x(x), m_y(y) {}
        double HorizontalOffset() const { return m_x; }
        double VerticalOffset() const { return m_y; }

    private:
        double m_x, m_y;
    };
}
