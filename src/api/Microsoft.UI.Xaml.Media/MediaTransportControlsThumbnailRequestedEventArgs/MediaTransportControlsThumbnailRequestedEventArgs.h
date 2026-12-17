// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.MediaTransportControlsThumbnailRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct MediaTransportControlsThumbnailRequestedEventArgs :
        MediaTransportControlsThumbnailRequestedEventArgsT<MediaTransportControlsThumbnailRequestedEventArgs>
    {
        using Stream = winrt::Windows::Storage::Streams::IInputStream;
        using Deferral = winrt::Windows::Foundation::Deferral;
        using Complete = std::function<void(Stream const&)>;

        explicit MediaTransportControlsThumbnailRequestedEventArgs(Complete deliver) :
            request(std::make_shared<Request>(std::move(deliver))) {}

        void SetThumbnailImage(Stream const& source)
        {
            if (!source) throw hresult_invalid_argument();
            std::scoped_lock lock(request->mutex);
            if (!request->deliver) throw hresult_illegal_method_call();
            request->stream = source;
        }

        Deferral GetDeferral()
        {
            std::scoped_lock lock(request->mutex);
            if (!deferral)
            {
                if (!request->deliver) throw hresult_illegal_method_call();
                // Capture only the request, never the args or the control.
                deferral = Deferral([pending = request] { pending->finish(); });
            }
            return deferral;
        }

        void finish_dispatch()
        {
            {
                std::scoped_lock lock(request->mutex);
                if (deferral) return;
            }
            request->finish();
        }

    private:
        struct Request
        {
            explicit Request(Complete callback) : deliver(std::move(callback)) {}
            void finish()
            {
                Complete callback;
                Stream image{ nullptr };
                {
                    std::scoped_lock lock(mutex);
                    callback = std::move(deliver);
                    image = std::move(stream);
                }
                if (callback && image) callback(image);
            }
            std::mutex mutex;
            Complete deliver;
            Stream stream{ nullptr };
        };
        std::shared_ptr<Request> request;
        Deferral deferral{ nullptr };
    };
}
