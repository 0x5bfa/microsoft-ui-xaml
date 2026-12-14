// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragTypes.h"
#include "runtime/Microsoft.UI.Xaml/DragOperationDeferral/DragOperationDeferral.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/ImageSource/ImageSource.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

namespace mux::runtime::drag
{
    using namespace winrt;

    Bitmap decode(Image const& image)
    {
        if (!image) throw hresult_invalid_argument();
        auto const& frame = get_self<xaml::Media::implementation::ImageSource>(image.as<xaml::Media::ImageSource>())->frame();
        if (!frame.pixels) throw hresult_illegal_method_call();
        using namespace winrt::Windows::Graphics::Imaging;
        return Bitmap::CreateCopyFromBuffer(frame.pixels, BitmapPixelFormat::Bgra8, frame.width, frame.height,
            BitmapAlphaMode::Premultiplied);
    }

    Point relative(Point point, xaml::UIElement const& element)
    {
        if (!element) return point;
        auto transform = xaml::implementation::UIElement::node(element).world_transform();
        if (!transform.Invert()) throw hresult_invalid_argument();
        auto local = transform.TransformPoint({ point.X, point.Y });
        return { local.x, local.y };
    }

    xaml::DragOperationDeferral Pending::defer(std::shared_ptr<Pending> const& state)
    {
        if (!dispatching) throw hresult_illegal_method_call();
        auto result = make<xaml::implementation::DragOperationDeferral>(state);
        ++count;
        return result;
    }

    winrt::Windows::Foundation::IAsyncAction Pending::finish()
    {
        dispatching = false;
        if (--count)
        {
            apartment_context thread;
            co_await resume_on_signal(ready.get());
            co_await thread;
        }
    }
}
