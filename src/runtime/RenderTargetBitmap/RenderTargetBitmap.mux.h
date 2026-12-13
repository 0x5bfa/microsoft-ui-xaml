// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.RenderTargetBitmap.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct RenderTargetBitmap : generated::RenderTargetBitmapT<RenderTargetBitmap>
    {
        using Async = winrt::Windows::Foundation::IAsyncAction;
        using Buffer = winrt::Windows::Storage::Streams::IBuffer;
        Async RenderAsync(Xaml::UIElement element, int32_t width = 0, int32_t height = 0);
        winrt::Windows::Foundation::IAsyncOperation<Buffer> GetPixelsAsync();
        Buffer pixels{ nullptr };
    };
}
