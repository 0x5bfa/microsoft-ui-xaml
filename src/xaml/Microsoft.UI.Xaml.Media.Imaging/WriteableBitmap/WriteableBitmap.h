// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.WriteableBitmap.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct WriteableBitmap : generated::WriteableBitmapT<WriteableBitmap>
    {
        WriteableBitmap(int32_t width, int32_t height);
        Buffer PixelBuffer();
        void Invalidate();
    };
}
