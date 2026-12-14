// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/winrt/Host.h"
#include <winrt/Windows.Media.Core.h>
#include <winrt/Windows.Media.Playback.h>

namespace mux::runtime::media
{
    namespace playback = winrt::Windows::Media::Playback;
    using Player = playback::MediaPlayer;
    using Session = playback::MediaPlaybackSession;
    using Item = playback::MediaPlaybackItem;
    using State = playback::MediaPlaybackState;
    using List = playback::MediaPlaybackList;
    using Breaks = playback::MediaBreakManager;
    using Time = winrt::Windows::Foundation::TimeSpan;

    Session current_session(Player const&);
    Item current_item(Player const&);
    winrt::handle swap_chain(Player const&);
    bool local_playback(Player const&);

    // Source and break changes can replace both the list item and the active
    // session. Always unregister from the objects we actually subscribed to.
    struct PlayerExtensions;
    struct Playback
    {
        enum class Command { Play, Pause, Next, Previous, Forward, Rewind };
        enum class Change { Source, Video, State, Looping };
        using Notify = std::function<void(Change)>;

        explicit Playback(Player const& value, Notify const& notify);
        ~Playback();
        Playback(Playback const&) = delete;
        Playback& operator=(Playback const&) = delete;
        void command(Command);
        void seek(Time position, bool scrub);
        void rate(double);
        void repeat();
        int repeat_mode() const;
        Player player{ nullptr };
        Session session{ nullptr };
        Item item{ nullptr };
        List list{ nullptr };
        Breaks breaks{ nullptr };

    private:
        Player::MediaOpened_revoker opened;
        Player::SourceChanged_revoker source;
        Session::NaturalVideoSizeChanged_revoker resized;
        Session::PlaybackStateChanged_revoker state;
        Session::BufferingEnded_revoker buffered;
        List::CurrentItemChanged_revoker current;
        Breaks::BreakStarted_revoker started;
        Breaks::BreakEnded_revoker ended;
        Breaks::BreakSkipped_revoker skipped;
        std::unique_ptr<PlayerExtensions> api;
        int64_t castingToken{}, loopToken{};
    };

    struct VideoLayout
    {
        winrt::Windows::Foundation::Rect destination;
        winrt::Windows::Foundation::Rect source;
    };

    // Captions, hit targets and the video itself use the same visible region.
    VideoLayout video_layout(Size bounds, Size natural, xaml::Media::Stretch stretch);
}
