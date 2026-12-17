// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.ScrollControllerAddScrollVelocityRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ScrollControllerAddScrollVelocityRequestedEventArgs::ScrollControllerAddScrollVelocityRequestedEventArgs(float value, winrt::Windows::Foundation::IReference<float> const& settings) :
            offset(value), options(settings) {}

    float ScrollControllerAddScrollVelocityRequestedEventArgs::OffsetVelocity() { return offset; }

    winrt::Windows::Foundation::IReference<float> ScrollControllerAddScrollVelocityRequestedEventArgs::InertiaDecayRate() { return options; }

    int32_t ScrollControllerAddScrollVelocityRequestedEventArgs::CorrelationId() { return id; }

    void ScrollControllerAddScrollVelocityRequestedEventArgs::CorrelationId(int32_t value) { id = value; }
}
