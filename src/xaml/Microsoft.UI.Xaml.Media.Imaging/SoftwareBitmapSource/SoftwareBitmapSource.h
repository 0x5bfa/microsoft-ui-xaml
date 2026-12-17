// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.SoftwareBitmapSource.mux.g.h"
#include <winrt/Windows.Graphics.Imaging.h>

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct SoftwareBitmapSource : generated::SoftwareBitmapSourceT<SoftwareBitmapSource>
    {
        using Bitmap = winrt::Windows::Graphics::Imaging::SoftwareBitmap;
        winrt::Windows::Foundation::IAsyncAction SetBitmapAsync(Bitmap);
        void Close();
    private:
        Bitmap source{ nullptr };
        uint64_t generation{};
        bool closed{};
    };
}
