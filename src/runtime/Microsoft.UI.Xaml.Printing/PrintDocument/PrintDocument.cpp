// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Printing/PrintDocument/PrintDocument.mux.h"
#include "runtime/Microsoft.UI.Xaml.Printing/PrintDocument/PrintJob.mux.h"
#include "runtime/Microsoft.UI.Xaml.Printing/PrintDocument/AddPagesEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Printing/PrintDocument/GetPreviewPageEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Printing/PrintDocument/PaginateEventArgs.mux.h"
#include <DocumentSource.h>
#include <PrintPreview.h>

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    namespace
    {
        using Options = winrt::Windows::Graphics::Printing::PrintTaskOptions;
        using DocumentSourceInterface = winrt::Windows::Graphics::Printing::IPrintDocumentSource;
        using Size = winrt::Windows::Foundation::Size;
        enum class Operation { BeginPreview, Paginate, MakePage, MakeDocument };

        Size page_size(Options const& options, uint32_t number)
        {
            auto size = options ? options.GetPageDescription(number).PageSize : Size{ 800, 800 };
            if (!(size.Width > 0 && size.Height > 0 && std::isfinite(size.Width) && std::isfinite(size.Height)))
                throw hresult_invalid_argument();
            return size;
        }

        void check_preview(HRESULT result)
        {
            // PrintManager disconnects the preview package as soon as the dialog closes.
            if (result != RPC_E_DISCONNECTED) check_hresult(result);
        }
    }

    struct PrintDocument::Preview
    {
        explicit Preview(mux::runtime::Lifetime& owner, uint64_t generation) :
            options(owner), generation(generation) {}

        mux::runtime::tracker_ref<Options> options;
        uint64_t generation;
        uint64_t revision{};
        com_ptr<::IPrintPreviewDxgiPackageTarget> target;
        com_ptr<ID2D1Device> device;
        std::map<uint32_t, Size> panes;
    };

    struct PrintDocument::Request
    {
        Operation operation;
        uint64_t generation{};
        PrintJob::Target package;
        agile_ref<Options> options;
        uint32_t page{};
        Size pane{};

        void cancel_print() const noexcept
        {
            if (operation == Operation::MakeDocument)
                if (auto target = package.get()) target->Cancel();
        }
    };

    // PrintManager retains this object, including after its XAML owner is released.
    // Neither the source nor any queued callback may keep that owner alive.
    struct PrintDocument::PageSource : implements<PageSource, DocumentSourceInterface,
        ::IPrintDocumentPageSource, ::IPrintPreviewPageCollection>
    {
        explicit PageSource(weak_ref<PrintDocument> owner) : m_owner(std::move(owner)) {}

        HRESULT __stdcall GetPreviewPageCollection(::IPrintDocumentPackageTarget* target,
            ::IPrintPreviewPageCollection** result) noexcept override
        {
            if (!result) return E_POINTER;
            *result = nullptr;
            auto hr = post(Operation::BeginPreview, target);
            if (FAILED(hr)) return hr;
            *result = static_cast<::IPrintPreviewPageCollection*>(this);
            (*result)->AddRef();
            return S_OK;
        }

        HRESULT __stdcall Paginate(uint32_t currentPage, ::IInspectable* settings) noexcept override
        {
            return post(Operation::Paginate, nullptr, settings, currentPage);
        }

        HRESULT __stdcall MakePage(uint32_t page, float width, float height) noexcept override
        {
            // After repagination PrintManager uses UINT32_MAX for the current page.
            return post(Operation::MakePage, nullptr, nullptr, page == UINT32_MAX ? 1 : page, { width, height });
        }

        HRESULT __stdcall MakeDocument(::IInspectable* settings, ::IPrintDocumentPackageTarget* target) noexcept override
        {
            return post(Operation::MakeDocument, target, settings);
        }

    private:
        HRESULT post(Operation operation, ::IPrintDocumentPackageTarget* target,
            ::IInspectable* settings = nullptr, uint32_t page = 0, Size pane = {}) noexcept
        {
            try
            {
                auto document = m_owner.get();
                if (!document) return E_UNEXPECTED;

                Request request{ operation };
                request.page = page;
                request.pane = pane;
                if (settings)
                {
                    com_ptr<::IInspectable> value;
                    value.copy_from(settings);
                    request.options = make_agile(value.as<Options>());
                }
                if (target)
                {
                    com_ptr<::IPrintDocumentPackageTarget> package;
                    package.copy_from(target);
                    request.package = make_agile(package);
                }
                request.generation = operation == Operation::BeginPreview || operation == Operation::MakeDocument
                    ? ++document->m_generation : document->m_generation.load();

                auto invoke = [weak = m_owner, request = std::move(request)]
                {
                    if (auto owner = weak.get()) owner->dispatch(request);
                    else request.cancel_print();
                };
                if (auto queue = document->DispatcherQueue())
                {
                    if (!queue.TryEnqueue(invoke)) return RO_E_CLOSED;
                }
                else
                {
                    document->tracking.check_thread();
                    invoke();
                }
                return S_OK;
            }
            catch (...) { return to_hresult(); }
        }

        weak_ref<PrintDocument> m_owner;
    };

    PrintDocument::~PrintDocument()
    {
        if (m_job) m_job->cancel();
    }

    PrintDocument::Object PrintDocument::initial(Property const& key)
    {
        if (&key != &DocumentSourceDescriptor) return DependencyObject::initial(key);
        auto source = make<PageSource>(get_weak());
        initialize(key, source);
        return source;
    }

    std::shared_ptr<PrintDocument::Preview> PrintDocument::preview() const
    {
        return m_preview && m_preview->generation == m_generation.load() ? m_preview : nullptr;
    }

    void PrintDocument::dispatch(Request const& request)
    {
        tracking.check_thread();
        if (request.generation != m_generation.load())
        {
            request.cancel_print();
            return;
        }
        auto options = request.options.get();
        if (request.options && !options)
        {
            request.cancel_print();
            return;
        }
        auto sender = get_strong().as<Printing::PrintDocument>();
        switch (request.operation)
        {
        case Operation::BeginPreview:
        {
            if (auto job = std::exchange(m_job, {})) job->cancel();
            m_preview.reset();
            auto next = std::make_shared<Preview>(tracking, request.generation);
            if (auto package = request.package.get())
            {
                auto hr = package->GetPackageTarget(ID_PREVIEWPACKAGETARGET_DXGI,
                    __uuidof(::IPrintPreviewDxgiPackageTarget), next->target.put_void());
                if (hr == RPC_E_DISCONNECTED) return;
                check_hresult(hr);
                if (!next->target) throw hresult_no_interface();
            }
            if (request.generation == m_generation.load()) m_preview = std::move(next);
            break;
        }
        case Operation::Paginate:
        {
            auto state = preview();
            if (!state) return;
            state->options.set(options);
            state->panes.clear();
            ++state->revision;
            raise<Printing::PaginateEventHandler>(L"Microsoft.UI.Xaml.Printing.PrintDocument.Paginate",
                sender, make<PaginateEventArgs>(options, static_cast<int32_t>(request.page)));
            break;
        }
        case Operation::MakePage:
        {
            auto state = preview();
            if (!state) return;
            state->panes[request.page] = request.pane;
            raise<Printing::GetPreviewPageEventHandler>(L"Microsoft.UI.Xaml.Printing.PrintDocument.GetPreviewPage",
                sender, make<GetPreviewPageEventArgs>(static_cast<int32_t>(request.page)));
            break;
        }
        case Operation::MakeDocument:
        {
            m_preview.reset();
            if (auto job = std::exchange(m_job, {})) job->cancel();
            std::shared_ptr<PrintJob> job;
            try
            {
                // Final pages share the first page description for the entire job.
                job = std::make_shared<PrintJob>(request.package, page_size(options, 1));
                if (request.generation != m_generation.load()) return;
                m_job = job;
                raise<Printing::AddPagesEventHandler>(L"Microsoft.UI.Xaml.Printing.PrintDocument.AddPages",
                    sender, make<AddPagesEventArgs>(options));
            }
            catch (...)
            {
                // An AddPages handler can pump messages or complete this job synchronously.
                if (!job) request.cancel_print();
                else if (m_job == job)
                {
                    m_job.reset();
                    job->cancel(to_hresult());
                }
                throw;
            }
            break;
        }
        }
    }

    void PrintDocument::SetPreviewPageCount(int32_t count, Printing::PreviewPageCountType const& type)
    {
        tracking.check_thread();
        if (auto state = preview(); state && state->target)
        {
            auto kind = type == Printing::PreviewPageCountType::Final ?
                ::PageCountType::FinalPageCount : ::PageCountType::IntermediatePageCount;
            check_preview(state->target->SetJobPageCount(kind, static_cast<uint32_t>(count)));
        }
    }

    void PrintDocument::SetPreviewPage(int32_t pageNumber, Xaml::UIElement const& pageVisual)
    {
        if (!pageVisual) throw hresult_invalid_argument();
        tracking.check_thread();
        auto state = preview();
        if (!state || !state->target) return;

        auto revision = state->revision;
        auto number = static_cast<uint32_t>(pageNumber);
        auto size = page_size(state->options.get(), number);
        auto pixels = size;
        float scale = 1;
        if (auto found = state->panes.find(number); found != state->panes.end())
        {
            scale = static_cast<float>(pageVisual.RasterizationScale());
            pixels = { found->second.Width * scale, found->second.Height * scale };
        }

        PrintPage page(pageVisual, size);
        // Layout can reenter the application, change settings or start final printing.
        if (state != preview() || state->revision != revision) return;
        auto surface = page.preview(state->device, pixels);
        if (state == preview() && state->revision == revision)
            check_preview(state->target->DrawPage(number, surface.get(), 96 * scale, 96 * scale));
    }

    void PrintDocument::InvalidatePreview()
    {
        tracking.check_thread();
        if (auto state = preview(); state && state->target)
        {
            ++state->revision;
            check_preview(state->target->InvalidatePreview());
        }
    }

    void PrintDocument::AddPage(Xaml::UIElement const& pageVisual)
    {
        if (!pageVisual) throw hresult_invalid_argument();
        tracking.check_thread();
        if (preview()) throw hresult_error(E_UNEXPECTED);
        if (auto job = m_job) job->add(pageVisual);
    }

    void PrintDocument::AddPagesComplete()
    {
        tracking.check_thread();
        if (preview()) throw hresult_error(E_UNEXPECTED);
        if (auto job = std::exchange(m_job, {})) job->complete();
    }
}
