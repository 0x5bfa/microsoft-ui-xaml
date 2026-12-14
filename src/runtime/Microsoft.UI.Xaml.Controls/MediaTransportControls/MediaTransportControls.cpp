// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.mux.h"
#include "MediaParts.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/MediaTransportControlsAutomationPeer/MediaTransportControlsAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using media::State;

    MediaTransportControls::MediaTransportControls() : position(std::make_shared<Position>()) {}

    MediaTransportControls::~MediaTransportControls()
    {
        if (timeout) timeout.Stop();
        if (tick) tick.Stop();
    }

    MediaTransportControls::Object MediaTransportControls::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        return Control::initial(key);
    }

    MediaTransportControls::Peer MediaTransportControls::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::MediaTransportControlsAutomationPeer>(
            self().as<Controls::MediaTransportControls>());
    }

    void MediaTransportControls::attach(Controls::MediaPlayerElement const& value)
    {
        auto player = value ? value.MediaPlayer() : nullptr;
        if (value == parent.get() && (events ? events->player : nullptr) == player)
        {
            update_state(false);
            return;
        }
        parent = value;
        connect_player();
    }

    void MediaTransportControls::changing_root(bool live)
    {
        suspended = !live;
        connect_player();
    }

    void MediaTransportControls::reset_parts()
    {
        parts.reset();
        connect_player();
    }

    void MediaTransportControls::connect_player()
    {
        auto generation = ++version;
        ++preview;
        if (tick) tick.Stop();
        if (timeout) timeout.Stop();
        events.reset();
        *position = {};
        error = {};
        playing = buffering = audioOnly = scrubbing = over = pressed = focused = false;
        shown = true;
        auto owner = parent.get();
        if (!parts || suspended || !owner || !owner.MediaPlayer())
        {
            if (parts) update_state(false);
            return;
        }

        auto queue = DispatcherQueue();
        auto post = [weak = get_weak(), queue, generation](auto action)
        {
            if (queue) queue.TryEnqueue([weak, generation, action]
            {
                auto target = weak.get();
                if (!target || target->version != generation) return;
                try { action(*target); }
                catch (hresult_error const& e)
                {
                    if (e.code() != E_ABORT && e.code() != RO_E_CLOSED) throw;
                }
            });
        };
        auto notify = [post](media::Playback::Change change)
        {
            post([change](MediaTransportControls& target)
            {
                if (change == media::Playback::Change::Source) target.connect_player();
                else target.sync();
            });
        };

        auto binding = std::make_shared<Events>(owner.MediaPlayer(), notify);
        auto session = binding->session;
        if (!session) return update_state(false);
        auto player = binding->player;
        auto refresh = [post](auto const&, auto const&)
        {
            post([](MediaTransportControls& target) { target.sync(); });
        };
        auto update = [post](auto const&, auto const&)
        {
            post([](MediaTransportControls& target) { target.update_position(); });
        };
        auto failure = [post](int code)
        {
            post([code](MediaTransportControls& target)
            {
                bool audio = target.events->audio_only();
                static constexpr UINT videoIds[]{ 5349, 5350, 5352, 5353, 5354 };
                static constexpr wchar_t const* videoErrors[]{ L"Error: Video playback was aborted",
                    L"Network Error: Unable to retrieve video", L"Error: Video could not be decoded",
                    L"Error: Unsupported video type or invalid file path", L"Error: An unknown error occurred" };
                static constexpr wchar_t const* audioErrors[]{ L"Error: Audio playback was aborted",
                    L"Network Error: Unable to retrieve audio", L"Error: Audio could not be decoded",
                    L"Error: Unsupported audio type or invalid file path", L"Error: An unknown error occurred" };
                target.error = media::resource(audio && code < 4 ? 5355 + code : videoIds[code],
                    audio ? audioErrors[code] : videoErrors[code]);
                target.Show();
                target.sync();
            });
        };
        binding->volume = player.VolumeChanged(auto_revoke, refresh);
        binding->muted = player.IsMutedChanged(auto_revoke, refresh);
        binding->failed = player.MediaFailed(auto_revoke, [failure](auto const&, auto const& args)
        {
            using Error = media::playback::MediaPlayerError;
            auto code = args.Error();
            failure(code == Error::Aborted ? 0 : code == Error::NetworkError ? 1 : code == Error::DecodingError ? 2 :
                code == Error::SourceNotSupported ? 3 : 4);
        });
        binding->ended = player.MediaEnded(auto_revoke, refresh);
        binding->duration = session.NaturalDurationChanged(auto_revoke, refresh);
        binding->rateChanged = session.PlaybackRateChanged(auto_revoke, refresh);
        binding->seekDone = session.SeekCompleted(auto_revoke, update);
        binding->buffering = session.BufferingProgressChanged(auto_revoke, update);
        binding->download = session.DownloadProgressChanged(auto_revoke, update);
        if (auto item = binding->item)
        {
            binding->audio = item.AudioTracksChanged(auto_revoke, refresh);
            binding->tracks = item.TimedMetadataTracksChanged(auto_revoke, refresh);
            binding->modes = item.TimedMetadataTracks().PresentationModeChanged(auto_revoke, refresh);
        }
        if (auto list = binding->list)
        {
            binding->itemFailed = list.ItemFailed(auto_revoke, [failure](auto const&, auto const& args)
            {
                using Error = media::playback::MediaPlaybackItemErrorCode;
                auto code = args.Error().ErrorCode();
                failure(code == Error::Aborted ? 0 : code == Error::NetworkError ? 1 : code == Error::DecodeError ? 2 :
                    code == Error::SourceNotSupportedError ? 3 : 4);
            });
        }
        auto manager = player.CommandManager();
        for (auto const& behavior : { manager.PlayBehavior(), manager.PauseBehavior(), manager.NextBehavior(),
            manager.PreviousBehavior(), manager.FastForwardBehavior(), manager.RewindBehavior(),
            manager.RateBehavior(), manager.PositionBehavior(), manager.AutoRepeatModeBehavior() })
            binding->behaviors.push_back(behavior.IsEnabledChanged(auto_revoke, refresh));

        if (!tick && queue)
        {
            tick = queue.CreateTimer();
            tick.Interval(std::chrono::milliseconds(250));
            tick.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto target = weak.get()) target->update_position();
            });
        }
        events = std::move(binding);
        sync(false);
    }

    void MediaTransportControls::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) reset_parts();
        Control::replaced(key, old, next);
        if (&key == &ShowAndHideAutomaticallyDescriptor)
        {
            if (ShowAndHideAutomatically()) schedule_hide();
            else Show();
        }
        if (key.owner == L"Microsoft.UI.Xaml.Controls.MediaTransportControls" || &key == &IsEnabledDescriptor)
            update_state(true);
    }

    void MediaTransportControls::sync(bool transition)
    {
        auto binding = events;
        if (!binding) return;
        auto state = binding->session.PlaybackState();
        bool previous = playing;
        bool previousBuffering = buffering;
        bool previousAudio = audioOnly;
        audioOnly = binding->audio_only();
        buffering = state == State::Buffering;
        if (!buffering) playing = state == State::Playing;
        if (playing) binding->position.revoke();
        else if (!binding->position)
        {
            binding->position = binding->session.PositionChanged(auto_revoke,
                [weak = get_weak(), queue = DispatcherQueue(), generation = version](auto const&, auto const&)
                {
                    if (queue) queue.TryEnqueue([weak, generation]
                    {
                        if (auto target = weak.get(); target && generation == target->version) target->update_position();
                    });
                });
        }
        if ((!playing || buffering || audioOnly) && !scrubbing) shown = true;
        if (previous != playing || previousBuffering != buffering || previousAudio != audioOnly || !transition)
            schedule_hide();
        update_state(transition);
    }

    void MediaTransportControls::schedule_hide()
    {
        if (timeout) timeout.Stop();
        if (!shown || !playing || buffering || audioOnly || !ShowAndHideAutomatically() ||
            over || pressed || focused || scrubbing || !error.empty()) return;
        if (!timeout)
        {
            auto queue = DispatcherQueue();
            if (!queue) return;
            timeout = queue.CreateTimer();
            timeout.Interval(std::chrono::seconds(3));
            timeout.IsRepeating(false);
            timeout.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto target = weak.get())
                {
                    if (!target->parts) return;
                    for (auto const& [name, part] : target->parts->named)
                        if (auto button = part.get().try_as<Controls::Button>(); button && button.Flyout() &&
                            button.Flyout().IsOpen()) return target->schedule_hide();
                    target->Hide();
                }
            });
        }
        timeout.Start();
    }

    void MediaTransportControls::set_shown(bool value)
    {
        auto changed = shown != value;
        shown = value;
        schedule_hide();
        if (changed)
        {
            update_state(true);
            InvalidateMeasure(); // The caption area excludes the visible control panel.
        }
    }

    void MediaTransportControls::Show() { tracking.check_thread(); set_shown(true); }
    void MediaTransportControls::Hide() { tracking.check_thread(); set_shown(false); }
    void MediaTransportControls::activity() { if (ShowAndHideAutomatically()) Show(); }
    void MediaTransportControls::toggle() { if (ShowAndHideAutomatically()) set_shown(!shown); }

    double MediaTransportControls::panel_height()
    {
        if (!shown || !parts || Visibility() != Xaml::Visibility::Visible) return 0;
        auto panel = part<Element>(L"ControlPanelGrid");
        return panel ? panel.ActualHeight() : 0;
    }

    void MediaTransportControls::track_panel(Input::PointerRoutedEventArgs const& args)
    {
        over = false;
        auto panel = part<Element>(L"ControlPanelGrid");
        if (!panel || args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch) return;
        auto point = args.GetCurrentPoint(panel).Position();
        over = point.X >= 0 && point.Y >= 0 && point.X < panel.ActualWidth() && point.Y < panel.ActualHeight();
    }

    void MediaTransportControls::OnPointerMoved(Input::PointerRoutedEventArgs const& args)
    {
        track_panel(args);
        activity();
    }

    void MediaTransportControls::OnPointerEntered(Input::PointerRoutedEventArgs const& args) { OnPointerMoved(args); }

    void MediaTransportControls::OnPointerExited(Input::PointerRoutedEventArgs const&)
    {
        over = pressed = false;
        schedule_hide();
    }

    void MediaTransportControls::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        pressed = true;
        track_panel(args);
        activity();
    }

    void MediaTransportControls::OnPointerReleased(Input::PointerRoutedEventArgs const& args)
    {
        // A captured button can release above the video without an intervening exit.
        pressed = false;
        track_panel(args);
        schedule_hide();
    }

    void MediaTransportControls::OnPointerCanceled(Input::PointerRoutedEventArgs const& args) { OnPointerReleased(args); }
    void MediaTransportControls::OnPointerCaptureLost(Input::PointerRoutedEventArgs const& args) { OnPointerReleased(args); }

    void MediaTransportControls::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        auto from = args.OriginalSource().try_as<Visual>();
        focused = from && from.FocusState() != Xaml::FocusState::Pointer;
        if (focused && (from == part<Element>(L"VerticalVolumeSlider") || from == part<Element>(L"VolumeButton")))
            verticalVolume = true;
        activity();
    }

    void MediaTransportControls::OnLostFocus(Xaml::RoutedEventArgs const&) { focused = false; schedule_hide(); }

    void MediaTransportControls::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled()) return;
        activity();
        if (args.Key() == mux::runtime::Key::Space && events)
        {
            command(L"PlayPauseButton", nullptr);
            args.Handled(true);
        }
    }
}
