// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.RefreshInteractionRatioChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    RefreshInteractionRatioChangedEventArgs::RefreshInteractionRatioChangedEventArgs(double value) : ratio(value) {}

    double RefreshInteractionRatioChangedEventArgs::InteractionRatio() const { return ratio; }
}
