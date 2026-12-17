// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Line.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Line : generated::LineT<Line>
    {
        Outline outline(Size, Subscriptions&) override
        {
            return mux::runtime::geometry::line({ float(X1()), float(Y1()) }, { float(X2()), float(Y2()) });
        }
    };
}
