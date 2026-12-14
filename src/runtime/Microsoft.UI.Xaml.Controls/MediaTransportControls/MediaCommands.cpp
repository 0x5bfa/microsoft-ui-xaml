// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.mux.h"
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

    void MediaTransportControls::menu(hstring const& name, ButtonPart const& sender)
    {
        auto binding = events;
        if (!binding || !sender) return;
        Controls::MenuFlyout menu{ nullptr };
        Element anchor{ nullptr };
        if (name == L"AudioSelectionButton")
        {
            anchor = part<Element>(L"AvailableAudioTracksMenuFlyoutTarget");
            if (anchor) menu = Primitives::FlyoutBase::GetAttachedFlyout(anchor).try_as<Controls::MenuFlyout>();
        }
        if (!menu) menu = Controls::MenuFlyout();
        menu.ShouldConstrainToRootBounds(true);
        menu.Items().Clear();
        auto add = [&](hstring text, bool selected, auto action)
        {
            Controls::MenuFlyoutItem item;
            if (selected) text = text + L" " + media::resource(5078, L"(On)");
            item.Text(text);
            item.Click([weak = get_weak(), generation = version, action](auto const&, auto const&)
            {
                auto target = weak.get();
                if (!target || generation != target->version) return;
                if (auto current = target->events) action(*current);
            });
            menu.Items().Append(item);
        };
        if (name == L"PlaybackRateButton")
        {
            auto rate = binding->session.PlaybackRate();
            std::set<double> rates{ .25, .5, 1., 1.5, 2., rate };
            for (double entry : rates)
            {
                wchar_t text[32]{};
                swprintf_s(text, L"%.2f", entry);
                add(text, entry == rate, [entry](Events& current) { current.rate(entry); });
            }
        }
        else if (name == L"CCSelectionButton" && binding->item)
        {
            auto tracks = binding->item.TimedMetadataTracks();
            int selected = -1;
            for (uint32_t i = 0; i < tracks.Size(); ++i)
                if (tracks.GetPresentationMode(i) == TrackMode::PlatformPresented) selected = int(i);
            auto choose = [](int value)
            {
                return [value](Events& current)
                {
                    auto tracks = current.item.TimedMetadataTracks();
                    for (uint32_t i = 0; i < tracks.Size(); ++i)
                        if (tracks.GetPresentationMode(i) == TrackMode::PlatformPresented && int(i) != value)
                            tracks.SetPresentationMode(i, TrackMode::Hidden);
                    if (value >= 0 && uint32_t(value) < tracks.Size()) tracks.SetPresentationMode(value, TrackMode::PlatformPresented);
                };
            };
            if (selected >= 0) add(media::resource(5099, L"Off"), false, choose(-1));
            for (uint32_t i = 0; i < tracks.Size(); ++i)
            {
                auto track = tracks.GetAt(i);
                using Kind = winrt::Windows::Media::Core::TimedMetadataKind;
                auto kind = track.TimedMetadataKind();
                if (kind == Kind::Caption || kind == Kind::Subtitle || kind == Kind::ImageSubtitle)
                    add(track_name(track.as<winrt::Windows::Media::Core::IMediaTrack>(), i), int(i) == selected, choose(int(i)));
            }
        }
        else if (binding->item)
        {
            auto tracks = binding->item.AudioTracks();
            for (uint32_t i = 0; i < tracks.Size(); ++i)
                add(track_name(tracks.GetAt(i), i), int(i) == tracks.SelectedIndex(), [i](Events& current)
                {
                    auto tracks = current.item.AudioTracks();
                    if (i < tracks.Size()) tracks.SelectedIndex(i);
                });
        }
        if (!menu.Items().Size()) return;
        if (anchor) menu.ShowAt(anchor);
        else if (auto button = sender.try_as<Controls::Button>()) button.Flyout(menu);
        else menu.ShowAt(sender);
    }

    void MediaTransportControls::cast(ButtonPart const& sender)
    {
        auto binding = events;
        if (!binding || !sender || !host()) return;
        namespace casting = winrt::Windows::Media::Casting;
        using Placement = winrt::Windows::UI::Popups::Placement;
        try
        {
            if (!binding->picker)
            {
                casting::CastingDevicePicker picker;
                if (auto window = host()->window)
                    check_hresult(picker.as<::IInitializeWithWindow>()->Initialize(window));
                picker.Filter().SupportedCastingSources().Append(binding->player.GetAsCastingSource());
                binding->selected = picker.CastingDeviceSelected(auto_revoke,
                    [weak = get_weak(), generation = version, queue = DispatcherQueue()](auto const&, auto const& args)
                    {
                        if (queue) queue.TryEnqueue([weak, generation, device = args.SelectedCastingDevice()]
                        {
                            auto target = weak.get();
                            if (!target || target->version != generation || !target->events) return;
                            auto current = target->events;
                            current->connection = device.CreateCastingConnection();
                            (void)current->connection.RequestStartCastingAsync(current->player.GetAsCastingSource());
                        });
                    });
                binding->picker = picker;
            }
            binding->picker.Show(node(sender).absolute(), Placement::Above);
        }
        catch (hresult_error const&)
        {
            sender.Visibility(Xaml::Visibility::Collapsed);
            parts->visible[L"CastButton"] = false;
        }
    }

    void MediaTransportControls::command(hstring const& name, ButtonPart const& button)
    {
        auto binding = events;
        if (!binding) return;
        using Command = media::Playback::Command;
        auto player = binding->player;
        auto session = binding->session;
        activity();
        if (name == L"PlayPauseButton" || name == L"PlayPauseButtonOnLeft")
        {
            if (playing && (session.PlaybackRate() < 0 || session.PlaybackRate() > 2)) binding->rate(1);
            else binding->command(playing ? Command::Pause : Command::Play);
        }
        else if (name == L"StopButton")
        {
            binding->command(Command::Pause);
            binding->seek({}, false);
        }
        else if (name == L"SkipForwardButton" || name == L"TimeRemainingElement")
            binding->seek(session.Position() + std::chrono::seconds(30), false);
        else if (name == L"SkipBackwardButton" || name == L"TimeElapsedElement")
            binding->seek(session.Position() - std::chrono::seconds(name == L"TimeElapsedElement" ? 30 : 10), false);
        else if (name == L"PreviousTrackButton") binding->command(Command::Previous);
        else if (name == L"NextTrackButton") binding->command(Command::Next);
        else if (name == L"FastForwardButton" || name == L"RewindButton")
        {
            bool forward = name == L"FastForwardButton";
            double rate = forward ? 2. : -2.;
            auto supported = session.IsSupportedPlaybackRateRange(rate, rate);
            binding->command(forward ? Command::Forward : Command::Rewind);
            if (!supported && FastPlayFallbackBehaviour() == Media::FastPlayFallbackBehaviour::Skip)
                binding->seek(session.Position() + std::chrono::seconds(forward ? 30 : -10), false);
        }
        else if (name == L"AudioMuteButton" || name == L"VolumeButton")
        {
            if (name == L"VolumeButton" && part<Element>(L"VerticalVolumeSlider"))
            {
                verticalVolume = !verticalVolume;
                go_to_state(verticalVolume ? L"VolumeSliderVisible" : L"VolumeSliderCollapsed", true);
                player.IsMuted(!verticalVolume);
            }
            else player.IsMuted(!player.IsMuted());
        }
        else if (name == L"RepeatButton") binding->repeat();
        else if (name == L"CastButton") cast(button);
        else if (name == L"PlaybackRateButton" || name == L"AudioTracksSelectionButton" ||
            name == L"AudioSelectionButton" || name == L"CCSelectionButton") menu(name, button);
        else if (auto owner = parent.get())
        {
            if (name == L"ZoomButton")
                owner.Stretch(owner.Stretch() == Media::Stretch::UniformToFill ? Media::Stretch::Uniform : Media::Stretch::UniformToFill);
            if (name == L"FullWindowButton") owner.IsFullWindow(!owner.IsFullWindow());
        }
    }
}
