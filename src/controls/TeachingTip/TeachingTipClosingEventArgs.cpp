// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TeachingTipClosingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TeachingTipClosingEventArgs::TeachingTipClosingEventArgs(TeachingTipCloseReason reason, std::function<void(bool)> complete) : m_reason(reason), m_complete(std::move(complete)) {}

    TeachingTipCloseReason TeachingTipClosingEventArgs::Reason() const noexcept { return m_reason; }

    bool TeachingTipClosingEventArgs::Cancel() const noexcept { return m_cancel; }

    void TeachingTipClosingEventArgs::Cancel(bool value) noexcept { m_cancel = value; }

    winrt::Windows::Foundation::Deferral TeachingTipClosingEventArgs::GetDeferral()
    {
            CheckThread();
            if (!m_outstanding) throw hresult_illegal_method_call();
            winrt::Windows::Foundation::Deferral deferral([args = get_strong()] { args->Complete(); });
            ++m_outstanding;
            return deferral;
        }

    void TeachingTipClosingEventArgs::Complete()
    {
            CheckThread();
            if (!m_outstanding) throw hresult_illegal_method_call();
            if (--m_outstanding == 0 && m_complete)
            {
                auto callback = std::move(m_complete);
                callback(m_cancel);
            }
        }

    void TeachingTipClosingEventArgs::CheckThread() const
    {
            if (GetCurrentThreadId() != m_thread) throw hresult_wrong_thread();
        }
}
