// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Graphics.Printing.h>
#include "Printing.PrintDocument.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    struct PrintJob;

    struct PrintDocument : generated::PrintDocumentT<PrintDocument>
    {
        ~PrintDocument();
        Object initial(Property const& key) override;
        void AddPage(Xaml::UIElement const& pageVisual);
        void AddPagesComplete();
        void SetPreviewPageCount(int32_t count, Printing::PreviewPageCountType const& type);
        void SetPreviewPage(int32_t pageNumber, Xaml::UIElement const& pageVisual);
        void InvalidatePreview();

    private:
        struct PageSource;
        struct Request;
        struct Preview;
        void dispatch(Request const& request);
        std::shared_ptr<Preview> preview() const;

        // PrintManager may end preview on a worker thread during a XAML callback.
        // Only this serial number is shared. The targets and page state stay on the UI thread.
        std::atomic<uint64_t> m_generation{};
        std::shared_ptr<Preview> m_preview;
        std::shared_ptr<PrintJob> m_job;
    };
}
