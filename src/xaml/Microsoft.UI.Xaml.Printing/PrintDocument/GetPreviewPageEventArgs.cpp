// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Printing.GetPreviewPageEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    GetPreviewPageEventArgs::GetPreviewPageEventArgs(int32_t page) : m_page(page) {}

    int32_t GetPreviewPageEventArgs::PageNumber()
    {
            tracking.check_thread();
            return m_page;
        }
}
