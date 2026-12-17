// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Graphics.Printing.h>
#include "Printing.PaginateEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    struct PaginateEventArgs : mux::runtime::Tracked<PaginateEventArgs,
        PaginateEventArgsT<PaginateEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Options = winrt::Windows::Graphics::Printing::PrintTaskOptions;
        PaginateEventArgs() = default;
        explicit PaginateEventArgs(Options const& options, int32_t page);

        Options PrintTaskOptions();

        int32_t CurrentPreviewPageNumber();

    private:
        int32_t m_page{};
        mux::runtime::tracker_ref<Options> m_options{ tracking };
    };
}
