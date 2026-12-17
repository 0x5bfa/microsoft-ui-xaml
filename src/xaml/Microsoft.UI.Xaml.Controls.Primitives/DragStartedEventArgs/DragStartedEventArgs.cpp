// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.DragStartedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    DragStartedEventArgs::DragStartedEventArgs(double x, double y) :
            m_x(x), m_y(y) {}

    double DragStartedEventArgs::HorizontalOffset() const { return m_x; }

    double DragStartedEventArgs::VerticalOffset() const { return m_y; }
}
