// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InfoBarClosingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InfoBarClosingEventArgs : InfoBarClosingEventArgsT<InfoBarClosingEventArgs>
    {
        explicit InfoBarClosingEventArgs(InfoBarCloseReason reason);
        InfoBarCloseReason Reason() const noexcept;
        bool Cancel() const noexcept;
        void Cancel(bool value) noexcept;

    private:
        InfoBarCloseReason const m_reason;
        bool m_cancel{};
    };
}
