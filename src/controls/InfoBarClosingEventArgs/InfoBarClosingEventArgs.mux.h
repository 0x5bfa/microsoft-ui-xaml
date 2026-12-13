// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InfoBarClosingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InfoBarClosingEventArgs : InfoBarClosingEventArgsT<InfoBarClosingEventArgs>
    {
        explicit InfoBarClosingEventArgs(InfoBarCloseReason reason) : m_reason(reason) {}
        InfoBarCloseReason Reason() const noexcept { return m_reason; }
        bool Cancel() const noexcept { return m_cancel; }
        void Cancel(bool value) noexcept { m_cancel = value; }

    private:
        InfoBarCloseReason const m_reason;
        bool m_cancel{};
    };
}
