// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "Controls.Primitives.DragDeltaEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct DragDeltaEventArgs : DragDeltaEventArgsT<DragDeltaEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        DragDeltaEventArgs(double x, double y) :
            m_x(x), m_y(y) {}
        double HorizontalChange() const { return m_x; }
        double VerticalChange() const { return m_y; }

    private:
        double m_x, m_y;
    };
}
