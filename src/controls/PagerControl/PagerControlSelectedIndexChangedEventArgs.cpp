// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.PagerControlSelectedIndexChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    PagerControlSelectedIndexChangedEventArgs::PagerControlSelectedIndexChangedEventArgs(int32_t previous, int32_t current) :
            m_previous(previous), m_current(current) {}

    int32_t PagerControlSelectedIndexChangedEventArgs::NewPageIndex() const noexcept { return m_current; }

    int32_t PagerControlSelectedIndexChangedEventArgs::PreviousPageIndex() const noexcept { return m_previous; }
}
