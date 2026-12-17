// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "Controls.Primitives.DragCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct DragCompletedEventArgs : DragCompletedEventArgsT<DragCompletedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        DragCompletedEventArgs(double x, double y, bool canceled);
        double HorizontalChange() const;
        double VerticalChange() const;
        bool Canceled() const;

    private:
        double m_x, m_y;
        bool m_canceled;
    };
}
