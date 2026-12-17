// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "Controls.Primitives.DragDeltaEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct DragDeltaEventArgs : DragDeltaEventArgsT<DragDeltaEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        DragDeltaEventArgs(double x, double y);
        double HorizontalChange() const;
        double VerticalChange() const;

    private:
        double m_x, m_y;
    };
}
