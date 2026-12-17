// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Imaging.DownloadProgressEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    int32_t DownloadProgressEventArgs::Progress() const { return percent; }

    void DownloadProgressEventArgs::Progress(int32_t value) { percent = value; }
}
