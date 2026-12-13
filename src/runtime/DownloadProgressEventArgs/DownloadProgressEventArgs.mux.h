// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.DownloadProgressEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct DownloadProgressEventArgs : mux::runtime::Tracked<DownloadProgressEventArgs, DownloadProgressEventArgsT<DownloadProgressEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        int32_t Progress() const { return percent; }
        void Progress(int32_t value) { percent = value; }
        int32_t percent{};
    };
}
