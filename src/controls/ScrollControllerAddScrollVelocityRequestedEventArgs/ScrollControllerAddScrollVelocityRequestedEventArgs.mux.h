// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ScrollControllerAddScrollVelocityRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ScrollControllerAddScrollVelocityRequestedEventArgs : ScrollControllerAddScrollVelocityRequestedEventArgsT<ScrollControllerAddScrollVelocityRequestedEventArgs>
    {
        ScrollControllerAddScrollVelocityRequestedEventArgs(float value, winrt::Windows::Foundation::IReference<float> const& settings) :
            offset(value), options(settings) {}
        float OffsetVelocity() { return offset; }
        winrt::Windows::Foundation::IReference<float> InertiaDecayRate() { return options; }
        int32_t CorrelationId() { return id; }
        void CorrelationId(int32_t value) { id = value; }

    private:
        float offset;
        winrt::Windows::Foundation::IReference<float> options;
        int32_t id{ -1 };
    };
}
