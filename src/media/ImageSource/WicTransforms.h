// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/base.h>
#include <wincodec.h>

namespace mux::runtime
{
    WICBitmapTransformOptions wic_image_orientation(IWICBitmapFrameDecode& frame) noexcept;
    inline bool wic_swaps_dimensions(WICBitmapTransformOptions orientation) noexcept
    {
        // 90 and 270 degree rotations have bit 0 set, with or without a flip.
        return (orientation & WICBitmapTransformRotate90) != 0;
    }
    winrt::com_ptr<IWICBitmapSource> convert_wic_pixels(
        IWICImagingFactory& factory, IWICBitmapFrameDecode& frame, IWICBitmapSource& pixels,
        WICBitmapTransformOptions orientation);
}
