// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.DragDeltaEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    DragDeltaEventArgs::DragDeltaEventArgs(double x, double y) :
            m_x(x), m_y(y) {}

    double DragDeltaEventArgs::HorizontalChange() const { return m_x; }

    double DragDeltaEventArgs::VerticalChange() const { return m_y; }
}
