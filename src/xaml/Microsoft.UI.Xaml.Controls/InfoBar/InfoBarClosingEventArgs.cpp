// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.InfoBarClosingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InfoBarClosingEventArgs::InfoBarClosingEventArgs(InfoBarCloseReason reason) : m_reason(reason) {}

    InfoBarCloseReason InfoBarClosingEventArgs::Reason() const noexcept { return m_reason; }

    bool InfoBarClosingEventArgs::Cancel() const noexcept { return m_cancel; }

    void InfoBarClosingEventArgs::Cancel(bool value) noexcept { m_cancel = value; }
}
