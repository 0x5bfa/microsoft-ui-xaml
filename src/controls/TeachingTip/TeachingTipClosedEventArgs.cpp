// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TeachingTipClosedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TeachingTipClosedEventArgs::TeachingTipClosedEventArgs(TeachingTipCloseReason reason) : m_reason(reason) {}

    TeachingTipCloseReason TeachingTipClosedEventArgs::Reason() const noexcept { return m_reason; }
}
