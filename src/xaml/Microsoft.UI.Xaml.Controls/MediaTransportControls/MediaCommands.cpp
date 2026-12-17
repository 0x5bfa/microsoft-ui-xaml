// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.h"
#include "MediaParts.h"
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.UI.Popups.h>
#include <shobjidl_core.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using TrackMode = media::playback::TimedMetadataTrackPresentationMode;

    static hstring track_name(winrt::Windows::Media::Core::IMediaTrack const& track, uint32_t index)
    {
        auto text = track.Label();
        auto language = track.Language();
        if (!language.empty() && language != L"und")
        {
            using Language = winrt::Windows::Globalization::Language;
            if (Language::IsWellFormed(language)) language = Language(language).DisplayName();
            if (text.empty()) text = language;
            else if (language != text) text = language + media::resource(5112, L" - ") + text;
        }
        if (text.empty()) text = media::resource(5077, L"untitled") + L" " + to_hstring(index + 1);
        return text;
    }

#define WINUI_XAML_FROM_MEDIACOMMANDS
#include "xaml/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.cpp"
#undef WINUI_XAML_FROM_MEDIACOMMANDS
}
