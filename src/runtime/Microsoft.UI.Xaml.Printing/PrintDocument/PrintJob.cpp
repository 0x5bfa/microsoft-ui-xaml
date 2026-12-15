// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Printing/PrintDocument/PrintJob.mux.h"
#include <wincodec.h>

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    PrintJob::PrintJob(Target const& target, PrintPage::Size size) :
        m_target(target), m_size(size), m_device(PrintPage::create_device())
    {
    }

    PrintJob::~PrintJob()
    {
        if (!m_complete) cancel();
    }

    void PrintJob::cancel(HRESULT error) noexcept
    {
        {
            std::scoped_lock lock(m_mutex);
            if (FAILED(m_result)) return;
            m_result = error;
            m_pages.clear();
        }
        if (auto target = m_target.get()) target->Cancel();
    }

    void PrintJob::add(Xaml::UIElement const& visual)
    {
        try
        {
            PrintPage page(visual, m_size);
            submit(page.record(m_device.get()));
        }
        catch (...)
        {
            // A lost device during printing cannot be replayed without duplicating pages.
            cancel(to_hresult());
            throw;
        }
    }

    void PrintJob::complete()
    {
        submit(nullptr);
    }

    void PrintJob::submit(com_ptr<ID2D1CommandList> page)
    {
        {
            std::scoped_lock lock(m_mutex);
            check_hresult(m_result);
            if (m_complete) throw hresult_illegal_method_call();
            if (page) m_pages.push_back(std::move(page));
            else m_complete = true;
            if (std::exchange(m_running, true)) return;
        }
        // The coroutine keeps the job alive independently of PrintDocument.
        try { (void)drain(shared_from_this()); }
        catch (...)
        {
            cancel(to_hresult());
            throw;
        }
    }

    winrt::Windows::Foundation::IAsyncAction PrintJob::drain(std::shared_ptr<PrintJob> job)
    {
        try
        {
            co_await resume_background();
            if (!job->m_control)
            {
                auto target = job->m_target.get();
                if (!target) throw hresult_error(RPC_E_DISCONNECTED);
                auto factory = create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
                check_hresult(job->m_device->CreatePrintControl(factory.get(), target.get(), nullptr, job->m_control.put()));
            }

            for (;;)
            {
                com_ptr<ID2D1CommandList> page;
                {
                    std::scoped_lock lock(job->m_mutex);
                    if (FAILED(job->m_result)) co_return;
                    if (job->m_pages.empty())
                    {
                        if (job->m_complete) break;
                        job->m_running = false;
                        co_return;
                    }
                    page = std::move(job->m_pages.front());
                    job->m_pages.pop_front();
                }
                check_hresult(job->m_control->AddPage(page.get(),
                    D2D1::SizeF(job->m_size.Width, job->m_size.Height), nullptr));
            }
            check_hresult(job->m_control->Close());
            job->m_control = nullptr;
        }
        catch (...)
        {
            job->cancel(to_hresult());
            job->m_control = nullptr;
        }
    }
}
