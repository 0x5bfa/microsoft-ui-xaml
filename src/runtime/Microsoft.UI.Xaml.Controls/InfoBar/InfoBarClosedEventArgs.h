// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InfoBarClosedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InfoBarClosedEventArgs : InfoBarClosedEventArgsT<InfoBarClosedEventArgs>
    {
        explicit InfoBarClosedEventArgs(InfoBarCloseReason reason) : m_reason(reason) {}
        InfoBarCloseReason Reason() const noexcept { return m_reason; }

    private:
        InfoBarCloseReason const m_reason;
    };
}
