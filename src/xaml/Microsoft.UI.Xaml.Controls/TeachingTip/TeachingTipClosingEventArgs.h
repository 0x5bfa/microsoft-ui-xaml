// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TeachingTipClosingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TeachingTipClosingEventArgs : TeachingTipClosingEventArgsT<TeachingTipClosingEventArgs>
    {
        TeachingTipClosingEventArgs(TeachingTipCloseReason reason, std::function<void(bool)> complete);

        TeachingTipCloseReason Reason() const noexcept;
        bool Cancel() const noexcept;
        void Cancel(bool value) noexcept;

        winrt::Windows::Foundation::Deferral GetDeferral();

        // The first outstanding reference belongs to the event dispatch itself.
        void Complete();

    private:
        void CheckThread() const;

        TeachingTipCloseReason const m_reason;
        std::function<void(bool)> m_complete;
        DWORD const m_thread{ GetCurrentThreadId() };
        uint32_t m_outstanding{ 1 };
        bool m_cancel{};
    };
}
