// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media.Imaging/SvgImageSource/SvgImageSource.h"
#include "xaml/Microsoft.UI.Xaml.Media.Imaging/SvgImageSource/SvgImageSourceFailedEventArgs.h"
#include "Media.Imaging.SvgImageSourceOpenedEventArgs.mux.g.h"
#include "xaml/hosting/Host.h"
#include <shcore.h>
#include <d2d1_3.h>
#include "SvgContext.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    SvgImageSource::Frame SvgImageSource::decode(Stream const& stream, double width, double height)
    {
        if (!stream || !stream.CanRead()) throw hresult_invalid_argument();
        com_ptr<IStream> input;
        check_hresult(CreateStreamOverRandomAccessStream(winrt::get_unknown(stream), __uuidof(IStream), input.put_void()));
        mux::runtime::Surface surface;
        auto context = mux::runtime::drawing_context(surface).as<ID2D1DeviceContext5>();
        com_ptr<ID2D1SvgDocument> svg;
        check_hresult(context->CreateSvgDocument(input.get(), D2D1::SizeF(300, 150), svg.put()));
        com_ptr<ID2D1SvgElement> root;
        svg->GetRoot(root.put());
        if (!root) throw hresult_invalid_argument();
        D2D1_SVG_LENGTH w{}, h{};
        D2D1_SVG_VIEWBOX box{};
        bool hasWidth = SUCCEEDED(root->GetAttributeValue(L"width", &w));
        bool hasHeight = SUCCEEDED(root->GetAttributeValue(L"height", &h));
        bool percent = (hasWidth && w.units == D2D1_SVG_LENGTH_UNITS_PERCENTAGE) ||
            (hasHeight && h.units == D2D1_SVG_LENGTH_UNITS_PERCENTAGE);
        bool viewBox = SUCCEEDED(root->GetAttributeValue(L"viewBox", D2D1_SVG_ATTRIBUTE_POD_TYPE_VIEWBOX,
            &box, sizeof(box))) && box.width > 0 && box.height > 0;
        auto naturalWidth = hasWidth && !percent ? w.value : viewBox ? box.width : 300.f;
        auto naturalHeight = hasHeight && !percent ? h.value : viewBox ? box.height : 150.f;
        if (viewBox && !percent && hasWidth != hasHeight)
        {
            if (hasWidth) naturalHeight = naturalWidth * box.height / box.width;
            else naturalWidth = naturalHeight * box.width / box.height;
        }
        if (!(naturalWidth > 0 && naturalHeight > 0)) throw hresult_invalid_argument();
        if (!(width > 0)) width = height > 0 ? height * naturalWidth / naturalHeight : naturalWidth;
        if (!(height > 0)) height = width * naturalHeight / naturalWidth;
        if (!(width > 0 && height > 0 && width <= 16384 && height <= 16384)) throw hresult_invalid_argument();
        auto frame = allocate(int64_t(std::ceil(width)), int64_t(std::ceil(height)));
        surface.width = frame.width;
        surface.height = frame.height;
        // As in the original decoder, wrap absolute dimensions so the SVG
        // retains its own preserveAspectRatio and nested viewBox semantics.
        auto viewport = D2D1::SizeF(float(frame.width), float(frame.height));
        if (percent) check_hresult(svg->SetViewportSize(viewport));
        else
        {
            com_ptr<ID2D1SvgDocument> container;
            check_hresult(context->CreateSvgDocument(nullptr, viewport, container.put()));
            com_ptr<ID2D1SvgElement> outer;
            container->GetRoot(outer.put());
            check_hresult(outer->AppendChild(root.get()));
            D2D1_SVG_VIEWBOX bounds{ 0, 0, naturalWidth, naturalHeight };
            check_hresult(outer->SetAttributeValue(L"viewBox", D2D1_SVG_ATTRIBUTE_POD_TYPE_VIEWBOX, &bounds, sizeof(bounds)));
            svg = std::move(container);
        }
        mux::runtime::Surface::Fill fill{ { 0, 0, viewport.width, viewport.height } };
        fill.draw = [svg](ID2D1RenderTarget* target, ID2D1Brush*)
        {
            com_ptr<ID2D1DeviceContext5> dc;
            check_hresult(target->QueryInterface(dc.put()));
            dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            dc->DrawSvgDocument(svg.get());
        };
        surface.fills.push_back(std::move(fill));
        surface.rasterize();
        std::memcpy(frame.pixels.data(), surface.pixels.data(), frame.pixels.Length());
        return frame;
    }

    void SvgImageSource::replaced(Property const& key, Object const& old, Object const& next)
    {
        ImageSource::replaced(key, old, next);
        if (&key == &UriSourceDescriptor) source = nullptr;
        else if (&key != &RasterizePixelWidthDescriptor && &key != &RasterizePixelHeightDescriptor) return;
        if (source || UriSource()) (void)load(UriSource(), source);
        else
        {
            ++generation;
            current = {};
            invalidate();
        }
    }

    SvgImageSource::Operation SvgImageSource::SetSourceAsync(Stream const& stream)
    {
        tracking.check_thread();
        if (!stream) throw hresult_invalid_argument();
        source = stream;
        return load(nullptr, stream);
    }

    SvgImageSource::Operation SvgImageSource::load(Uri uri, Stream stream)
    {
        using Status = Imaging::SvgImageSourceLoadStatus;
        using OpenedHandler = winrt::Windows::Foundation::TypedEventHandler<Imaging::SvgImageSource,
            Imaging::SvgImageSourceOpenedEventArgs>;
        using FailedHandler = winrt::Windows::Foundation::TypedEventHandler<Imaging::SvgImageSource,
            Imaging::SvgImageSourceFailedEventArgs>;
        auto lifetime = get_strong();
        auto version = ++generation;
        auto token = co_await get_cancellation_token();
        auto width = RasterizePixelWidth(), height = RasterizePixelHeight();
        apartment_context ui;
        Frame frame;
        auto status = Status::Success;
        hstring message;
        co_await resume_background();
        try
        {
            if (!stream)
            {
                using Reference = winrt::Windows::Storage::Streams::RandomAccessStreamReference;
                stream = co_await Reference::CreateFromUri(uri).OpenReadAsync();
            }
            auto copy = stream.CloneStream();
            copy.Seek(0);
            frame = decode(copy, width, height);
        }
        catch (hresult_error const& error)
        {
            status = stream ? Status::InvalidFormat : Status::NetworkError;
            message = error.message();
        }
        catch (...) { status = Status::Other; }
        co_await ui;
        if (version != generation || token()) throw hresult_canceled();
        auto owner = lifetime.as<Imaging::SvgImageSource>();
        if (status == Status::Success)
        {
            source = stream;
            current = std::move(frame);
            invalidate();
            raise<OpenedHandler>(L"Microsoft.UI.Xaml.Media.Imaging.SvgImageSource.Opened",
                owner, make<SvgImageSourceOpenedEventArgs>().as<Imaging::SvgImageSourceOpenedEventArgs>());
        }
        else
        {
            auto args = make_self<SvgImageSourceFailedEventArgs>(status);
            raise<FailedHandler>(L"Microsoft.UI.Xaml.Media.Imaging.SvgImageSource.OpenFailed",
                owner, args.as<Imaging::SvgImageSourceFailedEventArgs>());
            if (version == generation) notify_failure(message);
        }
        co_return status;
    }

    SvgImageSource::SvgImageSource(Uri const& uri) { UriSource(uri); }

    double SvgImageSource::DefaultRasterizePixelWidth() { return NAN; }

    double SvgImageSource::DefaultRasterizePixelHeight() { return NAN; }
}
