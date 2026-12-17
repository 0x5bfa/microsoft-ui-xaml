// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Imaging.WriteableBitmap.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    WriteableBitmap::WriteableBitmap(int32_t width, int32_t height)
    {
            current = allocate(width, height);
            initialize(PixelWidthDescriptor, box_value(width));
            initialize(PixelHeightDescriptor, box_value(height));
        }

    WriteableBitmap::Buffer WriteableBitmap::PixelBuffer() { tracking.check_thread(); return current.pixels; }

    void WriteableBitmap::Invalidate() { tracking.check_thread(); invalidate(); }
}
