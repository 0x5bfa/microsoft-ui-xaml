// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TeachingTipClosingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TeachingTipClosingEventArgs : TeachingTipClosingEventArgsT<TeachingTipClosingEventArgs>
    {
        TeachingTipClosingEventArgs(TeachingTipCloseReason reason, std::function<void(bool)> complete)
            : m_reason(reason), m_complete(std::move(complete)) {}

        TeachingTipCloseReason Reason() const noexcept { return m_reason; }
        bool Cancel() const noexcept { return m_cancel; }
        void Cancel(bool value) noexcept { m_cancel = value; }

        winrt::Windows::Foundation::Deferral GetDeferral()
        {
            CheckThread();
            if (!m_outstanding) throw hresult_illegal_method_call();
            winrt::Windows::Foundation::Deferral deferral([args = get_strong()] { args->Complete(); });
            ++m_outstanding;
            return deferral;
        }

        // The first outstanding reference belongs to the event dispatch itself.
        void Complete()
        {
            CheckThread();
            if (!m_outstanding) throw hresult_illegal_method_call();
            if (--m_outstanding == 0 && m_complete)
            {
                auto callback = std::move(m_complete);
                callback(m_cancel);
            }
        }

    private:
        void CheckThread() const
        {
            if (GetCurrentThreadId() != m_thread) throw hresult_wrong_thread();
        }

        TeachingTipCloseReason const m_reason;
        std::function<void(bool)> m_complete;
        DWORD const m_thread{ GetCurrentThreadId() };
        uint32_t m_outstanding{ 1 };
        bool m_cancel{};
    };
}
