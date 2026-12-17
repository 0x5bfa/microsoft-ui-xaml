// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.RangeBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct RangeBase : generated::RangeBaseT<RangeBase>
    {
        static double DefaultMaximum();
        static double DefaultSmallChange();
        static double DefaultLargeChange();
        void OnMinimumChanged(double, double);
        void OnMaximumChanged(double, double);
        void OnValueChanged(double, double);
        void replaced(Property const&, Object const&, Object const&) override;
    };
}
