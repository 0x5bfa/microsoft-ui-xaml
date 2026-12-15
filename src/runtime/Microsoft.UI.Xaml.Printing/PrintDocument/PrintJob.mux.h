// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Printing/PrintDocument/PrintPage.mux.h"
#include <DocumentTarget.h>
#include <deque>

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    // One consumer owns the print control. It only runs while there is work,
    // including when an application supplies more pages after AddPages returns.
    struct PrintJob : std::enable_shared_from_this<PrintJob>
    {
        using Target = agile_ref<::IPrintDocumentPackageTarget>;
        PrintJob(Target const& target, PrintPage::Size size);
        ~PrintJob();

        void add(Xaml::UIElement const& visual);
        void complete();
        void cancel(HRESULT error = E_ABORT) noexcept;

    private:
        void submit(com_ptr<ID2D1CommandList> page);
        static winrt::Windows::Foundation::IAsyncAction drain(std::shared_ptr<PrintJob> job);

        Target m_target;
        PrintPage::Size m_size;
        com_ptr<ID2D1Device> m_device;
        com_ptr<ID2D1PrintControl> m_control;
        std::mutex m_mutex;
        std::deque<com_ptr<ID2D1CommandList>> m_pages;
        HRESULT m_result{ S_OK };
        bool m_running{}, m_complete{};
    };
}
