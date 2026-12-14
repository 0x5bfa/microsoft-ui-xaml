// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "Controls.Primitives.DragCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct DragCompletedEventArgs : DragCompletedEventArgsT<DragCompletedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        DragCompletedEventArgs(double x, double y, bool canceled) :
            m_x(x), m_y(y), m_canceled(canceled) {}
        double HorizontalChange() const { return m_x; }
        double VerticalChange() const { return m_y; }
        bool Canceled() const { return m_canceled; }

    private:
        double m_x, m_y;
        bool m_canceled;
    };
}
