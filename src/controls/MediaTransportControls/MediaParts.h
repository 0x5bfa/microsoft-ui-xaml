// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "MediaTransportControls.mux.h"
#include "MediaStrings.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace media = mux::runtime::media;

    struct MediaTransportControls::Events : media::Playback
    {
        using Playback::Playback;
        using Behavior = media::playback::MediaPlaybackCommandManagerCommandBehavior;
        Player::VolumeChanged_revoker volume;
        Player::IsMutedChanged_revoker muted;
        Player::MediaFailed_revoker failed;
        Player::MediaEnded_revoker ended;
        media::List::ItemFailed_revoker itemFailed;
        media::Session::NaturalDurationChanged_revoker duration;
        media::Session::PositionChanged_revoker position;
        media::Session::PlaybackRateChanged_revoker rateChanged;
        media::Session::SeekCompleted_revoker seekDone;
        media::Session::BufferingProgressChanged_revoker buffering;
        media::Session::DownloadProgressChanged_revoker download;
        media::Item::AudioTracksChanged_revoker audio;
        media::Item::TimedMetadataTracksChanged_revoker tracks;
        media::playback::MediaPlaybackTimedMetadataTrackList::PresentationModeChanged_revoker modes;
        std::vector<Behavior::IsEnabledChanged_revoker> behaviors;
        winrt::Windows::Media::Casting::CastingDevicePicker picker{ nullptr };
        winrt::Windows::Media::Casting::CastingDevicePicker::CastingDeviceSelected_revoker selected;
        winrt::Windows::Media::Casting::CastingConnection connection{ nullptr };
    };

    struct MediaTransportControls::Position
    {
        Time duration{}, current{};
    };

    struct MediaTransportControls::Parts
    {
        std::map<hstring, weak_ref<Element>> named;
        std::vector<ButtonPart::Click_revoker> clicks;
        std::vector<SliderPart::ValueChanged_revoker> values;
        std::vector<Visual::PointerWheelChanged_revoker> wheels;
        std::vector<std::function<void()>> remove;
        std::map<hstring, bool> visible;
        std::map<hstring, float> widths;
        ~Parts()
        {
            for (auto& revoke : remove) revoke();
        }
    };
}
