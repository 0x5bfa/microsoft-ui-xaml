// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.DragCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    DragCompletedEventArgs::DragCompletedEventArgs(double x, double y, bool canceled) :
            m_x(x), m_y(y), m_canceled(canceled) {}

    double DragCompletedEventArgs::HorizontalChange() const { return m_x; }

    double DragCompletedEventArgs::VerticalChange() const { return m_y; }

    bool DragCompletedEventArgs::Canceled() const { return m_canceled; }
}
