// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Printing.GetPreviewPageEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    struct GetPreviewPageEventArgs : mux::runtime::Tracked<GetPreviewPageEventArgs,
        GetPreviewPageEventArgsT<GetPreviewPageEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        GetPreviewPageEventArgs() = default;
        explicit GetPreviewPageEventArgs(int32_t page);

        int32_t PageNumber();

    private:
        int32_t m_page{};
    };
}
