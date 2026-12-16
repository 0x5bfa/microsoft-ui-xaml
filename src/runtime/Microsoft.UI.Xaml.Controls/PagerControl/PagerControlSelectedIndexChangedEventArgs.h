// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PagerControlSelectedIndexChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PagerControlSelectedIndexChangedEventArgs :
        PagerControlSelectedIndexChangedEventArgsT<PagerControlSelectedIndexChangedEventArgs>
    {
        PagerControlSelectedIndexChangedEventArgs(int32_t previous, int32_t current) :
            m_previous(previous), m_current(current) {}
        int32_t NewPageIndex() const noexcept { return m_current; }
        int32_t PreviousPageIndex() const noexcept { return m_previous; }

    private:
        int32_t const m_previous, m_current;
    };
}
