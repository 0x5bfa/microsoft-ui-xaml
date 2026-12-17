// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.BreadcrumbBarItemClickedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    BreadcrumbBarItemClickedEventArgs::BreadcrumbBarItemClickedEventArgs(IInspectable const& item, int32_t index) : m_index(index) { m_item.set(item); }

    winrt::Windows::Foundation::IInspectable BreadcrumbBarItemClickedEventArgs::Item() const { return m_item.get(); }

    int32_t BreadcrumbBarItemClickedEventArgs::Index() const noexcept { return m_index; }
}
