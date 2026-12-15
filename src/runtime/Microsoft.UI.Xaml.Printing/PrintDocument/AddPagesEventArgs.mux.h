// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Graphics.Printing.h>
#include "Printing.AddPagesEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    struct AddPagesEventArgs : mux::runtime::Tracked<AddPagesEventArgs,
        AddPagesEventArgsT<AddPagesEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Options = winrt::Windows::Graphics::Printing::PrintTaskOptions;
        AddPagesEventArgs() = default;
        explicit AddPagesEventArgs(Options const& options)
        {
            m_options.set(options);
        }

        Options PrintTaskOptions()
        {
            tracking.check_thread();
            return m_options.get();
        }

    private:
        mux::runtime::tracker_ref<Options> m_options{ tracking };
    };
}
