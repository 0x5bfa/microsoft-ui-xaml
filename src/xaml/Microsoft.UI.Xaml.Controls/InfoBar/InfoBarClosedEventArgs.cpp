// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.InfoBarClosedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InfoBarClosedEventArgs::InfoBarClosedEventArgs(InfoBarCloseReason reason) : m_reason(reason) {}

    InfoBarCloseReason InfoBarClosedEventArgs::Reason() const noexcept { return m_reason; }
}
