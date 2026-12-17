// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.MediaTransportControlsThumbnailRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    MediaTransportControlsThumbnailRequestedEventArgs::MediaTransportControlsThumbnailRequestedEventArgs(Complete deliver) :
            request(std::make_shared<Request>(std::move(deliver))) {}

    void MediaTransportControlsThumbnailRequestedEventArgs::SetThumbnailImage(Stream const& source)
    {
            if (!source) throw hresult_invalid_argument();
            std::scoped_lock lock(request->mutex);
            if (!request->deliver) throw hresult_illegal_method_call();
            request->stream = source;
        }

    MediaTransportControlsThumbnailRequestedEventArgs::Deferral MediaTransportControlsThumbnailRequestedEventArgs::GetDeferral()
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

    void MediaTransportControlsThumbnailRequestedEventArgs::finish_dispatch()
    {
            {
                std::scoped_lock lock(request->mutex);
                if (deferral) return;
            }
            request->finish();
        }
}
