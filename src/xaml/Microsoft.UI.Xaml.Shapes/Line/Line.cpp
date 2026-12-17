// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Shapes.Line.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    Line::Outline Line::outline(Size, Subscriptions&)
    {
            return mux::runtime::geometry::line({ float(X1()), float(Y1()) }, { float(X2()), float(Y2()) });
        }
}
