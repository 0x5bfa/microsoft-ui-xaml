// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Printing.PaginateEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    PaginateEventArgs::PaginateEventArgs(Options const& options, int32_t page) : m_page(page)
        {
            m_options.set(options);
        }

    PaginateEventArgs::Options PaginateEventArgs::PrintTaskOptions()
    {
            tracking.check_thread();
            return m_options.get();
        }

    int32_t PaginateEventArgs::CurrentPreviewPageNumber()
    {
            tracking.check_thread();
            return m_page;
        }
}
