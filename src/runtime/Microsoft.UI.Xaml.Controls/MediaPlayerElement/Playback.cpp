// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaPlayerPresenter/MediaPlayerPresenter.mux.h"
#include "Playback.h"
#include <FrameworkUdk/MediaPlayerExtension.h>
#include <FrameworkUdk/MediaPlaybackDataSourceExtension.h>

namespace mux::runtime::media
{
    using namespace winrt;
    namespace abi = ::ABI::Windows::Media::Playback;

    // FrameworkUdk ships with the composition runtime. Resolve its extension
    // points on demand, so an audio-only host need not load the video stack.
    struct PlayerExtensions
    {
        HMODULE module{ LoadLibraryExW(L"Microsoft.Internal.FrameworkUdk.dll", nullptr, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS) };
        ~PlayerExtensions() { if (module) FreeLibrary(module); }

        template<class T> T resolve(char const* name)
        {
            return module ? reinterpret_cast<T>(GetProcAddress(module, name)) : nullptr;
        }

        template<class T, class Value>
        bool send(Player const& player, char const* name, Value value)
        {
            auto invoke = resolve<T>(name);
            if (!invoke) return false;
            auto data = player.as<winrt::Windows::Media::Playback::IMediaPlayer2>();
            check_hresult(invoke(reinterpret_cast<abi::IMediaPlayer2*>(get_abi(data)), value));
            return true;
        }

        using Handler = ::ABI::Windows::Foundation::ITypedEventHandler<abi::MediaPlayer*, ::IInspectable*>;
        decltype(&MediaPlayerExtension_GetVideoSwapchainHandle) video =
            resolve<decltype(video)>("MediaPlayerExtension_GetVideoSwapchainHandle");
        decltype(&MediaPlayerExtension_GetCurrentMediaPlaybackItem) item =
            resolve<decltype(item)>("MediaPlayerExtension_GetCurrentMediaPlaybackItem");
        decltype(&MediaPlayerExtension_GetMediaPlayerCastingRenderLocation) location =
            resolve<decltype(location)>("MediaPlayerExtension_GetMediaPlayerCastingRenderLocation");
        decltype(&MediaPlayerExtension_AddCastingRenderLocationChanged) addCasting =
            resolve<decltype(addCasting)>("MediaPlayerExtension_AddCastingRenderLocationChanged");
        decltype(&MediaPlayerExtension_RemoveCastingRenderLocationChanged) removeCasting =
            resolve<decltype(removeCasting)>("MediaPlayerExtension_RemoveCastingRenderLocationChanged");
        decltype(&MediaPlayerExtension_AddIsLoopingEnabledChanged) addLoop =
            resolve<decltype(addLoop)>("MediaPlayerExtension_AddIsLoopingEnabledChanged");
        decltype(&MediaPlayerExtension_RemoveIsLoopingEnabledChanged) removeLoop =
            resolve<decltype(removeLoop)>("MediaPlayerExtension_RemoveIsLoopingEnabledChanged");
    };

    static auto raw(Player const& player)
    {
        return reinterpret_cast<abi::IMediaPlayer*>(get_abi(player));
    }

    Session current_session(Player const& player)
    {
        if (player)
        {
            try
            {
                auto breaks = player.BreakManager();
                return breaks && breaks.CurrentBreak() ? breaks.PlaybackSession() : player.PlaybackSession();
            }
            catch (hresult_error const&) {} // A shared player may already be closed.
        }
        return nullptr;
    }

    Item current_item(Player const& player)
    {
        if (!player) return nullptr;
        Item item{ nullptr };
        PlayerExtensions api;
        if (auto get = api.item)
        {
            if (SUCCEEDED(get(raw(player), reinterpret_cast<abi::IMediaPlaybackItem**>(put_abi(item)))) && item)
                return item;
        }
        auto source = player.Source();
        if (auto list = source.try_as<List>()) return list.CurrentItem();
        return source.try_as<Item>();
    }

    handle swap_chain(Player const& player)
    {
        PlayerExtensions api;
        auto get = api.video;
        if (!get) throw hresult_error(HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
        HANDLE value{};
        check_hresult(get(raw(player), &value));
        return handle{ value };
    }

    bool local_playback(Player const& player)
    {
        using Location = MediaPlayerExtension_MediaPlayerCastingRenderLocation;
        Location location{};
        PlayerExtensions api;
        if (auto get = api.location) get(raw(player), &location);
        return location != Location::RenderExternal;
    }

    Playback::Playback(Player const& value, Notify const& notify) : player(value), session(current_session(value))
    {
        if (!session) return;
        auto rebind = [notify](auto const&, auto const&) { notify(Change::Source); };
        auto refresh = [notify](auto const&, auto const&) { notify(Change::State); };
        auto video = [notify](auto const&, auto const&) { notify(Change::Video); };
        source = player.SourceChanged(auto_revoke, rebind);
        opened = player.MediaOpened(auto_revoke, video);
        list = player.Source().try_as<List>();
        if (list) current = list.CurrentItemChanged(auto_revoke, rebind);
        breaks = player.BreakManager();
        if (breaks)
        {
            started = breaks.BreakStarted(auto_revoke, rebind);
            ended = breaks.BreakEnded(auto_revoke, rebind);
            skipped = breaks.BreakSkipped(auto_revoke, rebind);
        }
        item = current_item(player);
        resized = session.NaturalVideoSizeChanged(auto_revoke, video);
        state = session.PlaybackStateChanged(auto_revoke, refresh);
        buffered = session.BufferingEnded(auto_revoke, refresh);

        api = std::make_unique<PlayerExtensions>();
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Player, Object>;
        Handler casting{ refresh };
        Handler looping{ [notify](auto const&, auto const&) { notify(Change::Looping); } };
        EventRegistrationToken token{};
        if (api->addCasting && api->removeCasting &&
            SUCCEEDED(api->addCasting(raw(player), reinterpret_cast<PlayerExtensions::Handler*>(get_abi(casting)), &token)))
            castingToken = token.value;
        if (api->addLoop && api->removeLoop &&
            SUCCEEDED(api->addLoop(raw(player), reinterpret_cast<PlayerExtensions::Handler*>(get_abi(looping)), &token)))
            loopToken = token.value;
    }

    Playback::~Playback()
    {
        if (castingToken) api->removeCasting(raw(player), { castingToken });
        if (loopToken) api->removeLoop(raw(player), { loopToken });
    }

    void Playback::command(Command action)
    {
        if (!session || !player.CommandManager().IsEnabled()) return;
        using Request = MediaPlaybackDataSourceExtension_MediaPlaybackCommands;
        static constexpr Request commands[]{ Request::MediaPlaybackCommand_Play, Request::MediaPlaybackCommand_Pause,
            Request::MediaPlaybackCommand_Next, Request::MediaPlaybackCommand_Previous,
            Request::MediaPlaybackCommand_FastForward, Request::MediaPlaybackCommand_Rewind };
        if (api->send<decltype(&MediaPlaybackDataSourceExtension_SendMediaPlaybackCommand)>(player,
            "MediaPlaybackDataSourceExtension_SendMediaPlaybackCommand", commands[static_cast<size_t>(action)])) return;

        switch (action)
        {
        case Command::Play: player.Play(); break;
        case Command::Pause: player.Pause(); break;
        case Command::Next: if (list) list.MoveNext(); break;
        case Command::Previous: if (list) list.MovePrevious(); break;
        default:
            double step = action == Command::Forward ? 2. : -2.;
            auto previous = session.PlaybackRate();
            auto next = previous * step > 0 && std::abs(previous) >= 2 ? previous * 2 : step;
            if (std::abs(next) > 16) next = 1;
            if (session.IsSupportedPlaybackRateRange(next, next)) session.PlaybackRate(next);
        }
    }

    void Playback::seek(Time value, bool scrub)
    {
        if (!session || !session.CanSeek()) return;
        value = std::max(value, Time{});
        auto duration = session.NaturalDuration();
        if (duration.count() > 0) value = std::min(value, duration);
        if (!scrub)
        {
            if (!player.CommandManager().IsEnabled()) return;
            if (api->send<decltype(&MediaPlaybackDataSourceExtension_SendPlaybackPositionChangeRequest)>(player,
                "MediaPlaybackDataSourceExtension_SendPlaybackPositionChangeRequest", value.count())) return;
        }
        session.Position(value);
    }

    void Playback::rate(double value)
    {
        if (!session || !player.CommandManager().IsEnabled()) return;
        if (!api->send<decltype(&MediaPlaybackDataSourceExtension_SendPlaybackRateChangeRequest)>(player,
            "MediaPlaybackDataSourceExtension_SendPlaybackRateChangeRequest", value)) session.PlaybackRate(value);
    }

    int Playback::repeat_mode() const
    {
        return player.IsLoopingEnabled() ? 1 : list && list.AutoRepeatEnabled() ? 2 : 0;
    }

    void Playback::repeat()
    {
        if (!session || !player.CommandManager().IsEnabled()) return;
        using Repeat = MediaPlaybackDataSourceExtension_RepeatMode;
        auto mode = static_cast<Repeat>((repeat_mode() + 1) % (list ? 3 : 2));
        if (api->send<decltype(&MediaPlaybackDataSourceExtension_SendRepeatModeChangeRequest)>(player,
            "MediaPlaybackDataSourceExtension_SendRepeatModeChangeRequest", mode)) return;
        player.IsLoopingEnabled(mode == Repeat::One);
        if (list) list.AutoRepeatEnabled(mode == Repeat::All);
    }

    VideoLayout video_layout(Size bounds, Size natural, xaml::Media::Stretch stretch)
    {
        using Stretch = xaml::Media::Stretch;
        if (bounds.Width <= 0 || bounds.Height <= 0 || natural.Width <= 0 || natural.Height <= 0) return {};
        auto x = bounds.Width / natural.Width;
        auto y = bounds.Height / natural.Height;
        if (stretch == Stretch::Uniform) x = y = std::min(x, y);
        if (stretch == Stretch::UniformToFill) x = y = std::max(x, y);
        if (stretch == Stretch::None) x = y = 1;
        float w = natural.Width * x, h = natural.Height * y;
        float width = std::min(bounds.Width, w), height = std::min(bounds.Height, h);
        // None crops at the top left. UniformToFill crops symmetrically.
        float left = stretch == Stretch::None ? 0.f : (w - width) / (2.f * w);
        float top = stretch == Stretch::None ? 0.f : (h - height) / (2.f * h);
        return { { (bounds.Width - width) / 2, (bounds.Height - height) / 2, width, height },
                 { left, top, width / w, height / h } };
    }
}
