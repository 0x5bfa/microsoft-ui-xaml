// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/base.h>
#include <wincodec.h>

namespace mux::runtime
{
    winrt::com_ptr<IWICBitmapSource> convert_wic_pixels(
        IWICImagingFactory& factory, IWICBitmapFrameDecode& frame, IWICBitmapSource& pixels);
}
