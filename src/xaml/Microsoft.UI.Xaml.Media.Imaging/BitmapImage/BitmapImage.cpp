// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media.Imaging/BitmapImage/BitmapImage.h"
#include "xaml/Microsoft.UI.Xaml.Media.Imaging/BitmapImage/DownloadProgressEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/ExceptionRoutedEventArgs/ExceptionRoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/Resources/ResourceStream.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    void BitmapImage::progress(int32_t percent)
    {
        auto args = make_self<DownloadProgressEventArgs>();
        args->Progress(percent);
        raise<Imaging::DownloadProgressEventHandler>(L"Microsoft.UI.Xaml.Media.Imaging.BitmapImage.DownloadProgress",
            get_strong().as<Imaging::BitmapImage>(), args.as<Imaging::DownloadProgressEventArgs>());
    }

    void BitmapImage::failed(hstring const& message)
    {
        auto owner = get_strong().as<Imaging::BitmapImage>();
        auto args = make_self<Xaml::implementation::ExceptionRoutedEventArgs>(message);
        args->original.set(owner);
        raise<Xaml::ExceptionRoutedEventHandler>(L"Microsoft.UI.Xaml.Media.Imaging.BitmapImage.ImageFailed",
            owner, args.as<Xaml::ExceptionRoutedEventArgs>());
        notify_failure(message);
    }

    uint64_t BitmapImage::begin_load()
    {
        auto version = ++generation;
        animation = nullptr;
        index = count = 0;
        Stop();
        if (version == generation) update(IsAnimatedBitmapDescriptor, Source::Inherited, box_value(false));
        return version;
    }

    void BitmapImage::replaced(Property const& key, Object const& old, Object const& next)
    {
        BitmapSource::replaced(key, old, next);
        if (&key == &AutoPlayDescriptor)
        {
            if (AutoPlay()) Play();
            else Stop();
            return;
        }
        if (&key != &UriSourceDescriptor && &key != &DecodePixelWidthDescriptor &&
            &key != &DecodePixelHeightDescriptor && &key != &DecodePixelTypeDescriptor) return;
        auto uri = UriSource();
        if (!uri && &key != &UriSourceDescriptor) return;
        auto version = begin_load();
        if (version != generation) return;
        if (!uri) publish({});
        else (void)load(uri, nullptr, version);
    }

    void BitmapImage::display(Stream const& stream, Sequence&& value, uint64_t version)
    {
        if (version != generation) return;
        count = value.count;
        delay = value.delay;
        if (count > 1) animation = stream;
        update(IsAnimatedBitmapDescriptor, Source::Inherited, box_value(count > 1));
        if (version != generation) return;
        publish(std::move(value.first));
        if (version != generation) return;
        if (AutoPlay()) Play();
        if (version != generation) return;
        auto owner = get_strong().as<Imaging::BitmapImage>();
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(owner);
        raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Media.Imaging.BitmapImage.ImageOpened",
            owner, args.as<Xaml::RoutedEventArgs>());
    }

    void BitmapImage::SetSource(Stream const& stream)
    {
        tracking.check_thread();
        auto version = begin_load();
        if (version != generation) return;
        Sequence decoded;
        try { decoded = read_frame(stream, 0, DecodePixelWidth(), DecodePixelHeight()); }
        catch (hresult_error const& error)
        {
            if (version == generation) failed(error.message());
            throw;
        }
        display(stream, std::move(decoded), version);
    }

    winrt::Windows::Foundation::IAsyncAction BitmapImage::SetSourceAsync(Stream stream)
    {
        tracking.check_thread();
        return load(nullptr, stream, begin_load());
    }

    winrt::Windows::Foundation::IAsyncAction BitmapImage::load(Uri uri, Stream stream, uint64_t version)
    {
        auto lifetime = get_strong();
        auto cancel = co_await get_cancellation_token();
        if (version != generation) co_return;
        auto width = DecodePixelWidth(), height = DecodePixelHeight();
        if (uri) progress(0);
        apartment_context ui;
        Sequence decoded;
        std::exception_ptr error;
        try
        {
            auto resource = mux::runtime::image_resource(uri);
            co_await resume_background();
            if (uri) stream = co_await mux::runtime::open_image_stream(uri, resource);
            if (!cancel()) decoded = read_frame(stream, 0, width, height);
        }
        catch (...) { error = std::current_exception(); }
        co_await ui;
        if (cancel()) throw hresult_canceled();
        if (version != generation) co_return;
        if (error)
        {
            try { std::rethrow_exception(error); }
            catch (hresult_error const& ex) { failed(ex.message()); }
            catch (...) { failed(L"Could not decode the image."); }
            if (!uri) std::rethrow_exception(error);
            co_return;
        }
        if (uri) progress(100);
        display(stream, std::move(decoded), version);
    }

    void BitmapImage::Stop()
    {
        tracking.check_thread();
        if (auto currentTimer = std::exchange(timer, nullptr)) currentTimer.Stop();
        if (IsPlaying()) update(IsPlayingDescriptor, Source::Inherited, box_value(false));
    }

    void BitmapImage::Play()
    {
        tracking.check_thread();
        if (!animation || timer) return;
        auto queue = DispatcherQueue();
        if (!queue) return;
        timer = queue.CreateTimer();
        timer.IsRepeating(false);
        timer.Interval(delay);
        timer.Tick([weak = get_weak()](auto const& sender, auto const&)
        {
            if (auto image = weak.get(); image && sender == image->timer) image->advance();
        });
        timer.Start();
        update(IsPlayingDescriptor, Source::Inherited, box_value(true));
    }

    winrt::fire_and_forget BitmapImage::advance()
    {
        auto lifetime = get_strong();
        auto currentTimer = timer;
        auto version = generation;
        auto next = (index + 1) % count;
        auto width = DecodePixelWidth(), height = DecodePixelHeight();
        auto stream = animation;
        apartment_context ui;
        Sequence frame;
        hstring message;
        co_await resume_background();
        try
        {
            auto copy = stream.CloneStream();
            copy.Seek(0);
            frame = read_frame(copy, next, width, height);
        }
        catch (hresult_error const& error) { message = error.message(); }
        catch (...) { message = L"Could not read the next frame."; }
        co_await ui;
        if (version != generation || currentTimer != timer) co_return;
        if (!frame.first.pixels)
        {
            Stop();
            failed(message);
            co_return;
        }
        index = next;
        delay = frame.delay;
        publish(std::move(frame.first));
        if (version != generation || currentTimer != timer) co_return;
        timer.Interval(delay);
        timer.Start();
    }

    BitmapImage::BitmapImage(Uri const& uri) { UriSource(uri); }

    bool BitmapImage::DefaultAutoPlay() { return true; }
}
