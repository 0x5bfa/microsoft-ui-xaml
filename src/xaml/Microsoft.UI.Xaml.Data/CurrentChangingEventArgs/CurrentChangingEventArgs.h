// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.CurrentChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct CurrentChangingEventArgs : CurrentChangingEventArgsT<CurrentChangingEventArgs>
    {
        explicit CurrentChangingEventArgs(bool cancelable = true) : m_cancelable(cancelable) {}

        bool IsCancelable() const { return m_cancelable; }
        bool Cancel() const { return m_cancel; }
        void Cancel(bool value)
        {
            if (!m_cancelable) throw hresult_error(E_UNEXPECTED);
            m_cancel = value;
        }

    private:
        bool m_cancelable;
        bool m_cancel{};
    };
}
