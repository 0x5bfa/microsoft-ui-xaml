// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media.Imaging/RenderTargetBitmap/RenderTargetBitmap.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    RenderTargetBitmap::Async RenderTargetBitmap::RenderAsync(Xaml::UIElement element, int32_t width, int32_t height)
    {
        tracking.check_thread();
        if (!element || width < 0 || height < 0) throw hresult_invalid_argument();
        element.UpdateLayout();
        auto& node = Xaml::implementation::UIElement::node(element);
        auto bounds = node.absolute();
        if (!(bounds.Width > 0 && bounds.Height > 0)) throw hresult_invalid_argument();

        auto scale = width ? width / bounds.Width :
            height ? height / bounds.Height : node.RasterizationScale();
        auto dimension = [](double size)
        {
            if (!(size > 0 && size <= 16384)) throw hresult_invalid_argument();
            return int32_t(std::ceil(size));
        };
        if (!width) width = dimension(bounds.Width * scale);
        if (!height) height = dimension(bounds.Height * scale);
        if (width > 16384 || height > 16384) throw hresult_invalid_argument();

        mux::runtime::Surface frame;
        frame.originX = bounds.X;
        frame.originY = bounds.Y;
        frame.width = width;
        frame.height = height;
        frame.scale = double(width) / bounds.Width;
        frame.scaleY = double(height) / bounds.Height;
        auto count = uint32_t(width * height);
        node.draw(frame, 1);
        frame.rasterize();
        if (auto owner = node.host()) owner->frame.device = frame.device;
        auto buffer = winrt::Windows::Storage::Streams::Buffer(count * 4);
        buffer.Length(count * 4);
        std::memcpy(buffer.data(), frame.pixels.data(), buffer.Length());
        current = { uint32_t(width), uint32_t(height), buffer };
        update(PixelWidthDescriptor, Source::Inherited, box_value(width));
        update(PixelHeightDescriptor, Source::Inherited, box_value(height));
        invalidate();
        co_return;
    }

    winrt::Windows::Foundation::IAsyncOperation<RenderTargetBitmap::Buffer> RenderTargetBitmap::GetPixelsAsync()
    {
        tracking.check_thread();
        if (!current.pixels) throw hresult_illegal_method_call();
        co_return current.pixels;
    }
}
