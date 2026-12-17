// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.CurrentChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    CurrentChangingEventArgs::CurrentChangingEventArgs(bool cancelable ) : m_cancelable(cancelable) {}

    bool CurrentChangingEventArgs::IsCancelable() const { return m_cancelable; }

    bool CurrentChangingEventArgs::Cancel() const { return m_cancel; }

    void CurrentChangingEventArgs::Cancel(bool value)
    {
            if (!m_cancelable) throw hresult_error(E_UNEXPECTED);
            m_cancel = value;
        }
}
